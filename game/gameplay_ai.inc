/*
 * gameplay_ai.inc - run setup, enemies, bullets, room waves, floor flow.
 */

static void initPlayer(int character) {
    Player &p = g_player;
    memset(&p, 0, sizeof(Player));
    p.character = character;
    p.maxHp = (character == 0) ? 8.0f : 7.0f;
    p.hp = p.maxHp;
    p.maxArmor = (character == 0) ? 6.0f : 5.0f;
    p.armor = p.maxArmor;
    p.maxEnergy = (character == 0) ? 100.0f : 120.0f;
    p.energy = p.maxEnergy;
    p.weapons[0] = W_PISTOL;
    p.weapons[1] = -1;
    p.curWeapon = 0;
    p.facing = 1;
    p.aimAngle = 0.0f;
    p.skillMaxCooldown = (character == 0) ? 9.0f : 1.6f;
    p.skillCooldown = 0.0f;
    p.invuln = 1.0f;
}

static void placePlayerAtStart() {
    Player &p = g_player;
    for (int i = 0; i < ROOM_GRID * ROOM_GRID; ++i) {
        Room &r = g_rooms[i];
        if (!r.exists || r.type != RT_START) continue;
        p.x = r.cx;
        p.y = r.cy;
        r.visited = 1;
        g_curRoom = i;
        break;
    }
    g_camX = clampf(p.x - 240.0f, 0.0f, (float)(WORLD_W - 480));
    g_camY = clampf(p.y - 136.0f, 0.0f, (float)(WORLD_H - 272));
}

static void startRun(int character) {
    uint32_t seed = (uint32_t)sceKernelGetSystemTimeLow() ^ 0x9E3779B9u ^ (uint32_t)(character * 2654435761u);
    if (seed == 0u) seed = 0x12345678u;
    g_rngState = seed;
    g_floor = 1;
    g_coins = 0;
    g_kills = 0;
    g_gameOver = false;
    g_worldTime = 0.0f;
    g_shake = 0.0f;
    initPlayer(character);
    generateFloor(g_floor);
    placePlayerAtStart();
    sfxTrigger(SFX_LEVEL);
}

static void goNextFloor() {
    g_floor++;
    Player &p = g_player;
    p.hp = minf(p.maxHp, p.hp + 1.5f);
    p.energy = minf(p.maxEnergy, p.energy + 20.0f);
    p.armor = p.maxArmor;
    p.invuln = 1.0f;
    p.dodgeTimer = 0.0f;
    generateFloor(g_floor);
    placePlayerAtStart();
    sfxTrigger(SFX_PORTAL);
    sfxTrigger(SFX_LEVEL);
}

/* ------------------------------------------------------------------ */
/* Enemy shooting helpers                                              */
/* ------------------------------------------------------------------ */
static void enemyFireRadial(float x, float y, int count, float speed, float offset,
                            float radius, float dmg, int visual) {
    if (count <= 0) return;
    for (int i = 0; i < count; ++i) {
        float a = offset + (float)i * 6.2831853f / (float)count;
        spawnEnemyBullet(visual, x + cosf(a) * 10.0f, y + sinf(a) * 10.0f,
                         cosf(a) * speed, sinf(a) * speed, radius, dmg);
    }
}

static void enemyFireFan(float x, float y, float baseAngle, int count, float step,
                         float speed, float radius, float dmg, int visual) {
    for (int i = 0; i < count; ++i) {
        float a = baseAngle + ((float)i - (float)(count - 1) * 0.5f) * step;
        spawnEnemyBullet(visual, x + cosf(a) * 10.0f, y + sinf(a) * 10.0f,
                         cosf(a) * speed, sinf(a) * speed, radius, dmg);
    }
}

static void tryEnemyMove(Enemy &e, float dx, float dy) {
    float r = e.radius * 0.55f;
    if (r < 5.0f) r = 5.0f;
    if (dx != 0.0f && !circleBlocked(e.x + dx, e.y, r)) e.x += dx;
    if (dy != 0.0f && !circleBlocked(e.x, e.y + dy, r)) e.y += dy;
    /* Do not let enemies wander far from the active room interior. */
    if (e.room >= 0) {
        Room &rm = g_rooms[e.room];
        float minX = (float)(rm.x0 * TILE_SIZE) + e.radius + 2.0f;
        float maxX = (float)((rm.x0 + ROOM_FLOOR_W) * TILE_SIZE) - e.radius - 2.0f;
        float minY = (float)(rm.y0 * TILE_SIZE) + e.radius + 2.0f;
        float maxY = (float)((rm.y0 + ROOM_FLOOR_H) * TILE_SIZE) - e.radius - 2.0f;
        e.x = clampf(e.x, minX, maxX);
        e.y = clampf(e.y, minY, maxY);
    }
}

/* ------------------------------------------------------------------ */
/* Enemy update                                                        */
/* ------------------------------------------------------------------ */
static void updateEnemies(float dt) {
    Player &p = g_player;
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Enemy &e = g_enemies[i];
        if (!e.active) continue;

        e.anim += dt;
        if (e.hitFlash > 0.0f) e.hitFlash -= dt;

        /* Burning damage over time (Staff of Flame). */
        if (e.burnTime > 0.0f) {
            e.burnTime -= dt;
            e.burnTick -= dt;
            if (rngInt(100) < 25) {
                spawnParticle(PK_FIRE, e.x + rngRange(-e.radius * 0.6f, e.radius * 0.6f),
                              e.y + rngRange(-e.radius * 0.6f, 0.0f), 0.0f, -30.0f,
                              0.3f, 10.0f, 0xFFFFFFFFu, 0);
            }
            if (e.burnTick <= 0.0f) {
                e.burnTick = 0.45f;
                e.hp -= 1.2f;
                e.hitFlash = 0.05f;
                if (e.hp <= 0.0f) { killEnemy(e); continue; }
            }
        }

        /* Knockback velocity decay. */
        if (fabsf(e.knockX) + fabsf(e.knockY) > 0.5f) {
            tryEnemyMove(e, e.knockX * dt, e.knockY * dt);
            float decay = expf(-9.0f * dt);
            e.knockX *= decay;
            e.knockY *= decay;
        }

        float dx = p.x - e.x, dy = p.y - e.y;
        float dist = sqrtf(dx * dx + dy * dy);
        if (dist < 0.001f) dist = 0.001f;
        float nx = dx / dist, ny = dy / dist;
        float ang = atan2f(dy, dx);
        float f = (float)g_floor;

        switch (e.type) {
            case ET_SHOOTER: {
                float strafe = (e.phase & 1) ? 1.0f : -1.0f;
                float vx = 0.0f, vy = 0.0f;
                if (dist > 150.0f) { vx = nx; vy = ny; }
                else if (dist < 85.0f) { vx = -nx; vy = -ny; }
                else { vx = -ny * strafe; vy = nx * strafe; }
                float spd = 46.0f + f * 2.0f;
                tryEnemyMove(e, vx * spd * dt, vy * spd * dt);
                e.timer -= dt;
                if (e.timer <= 0.0f && dist < 330.0f) {
                    float a = ang + rngRange(-0.07f, 0.07f);
                    float bs = 96.0f + f * 6.0f;
                    spawnEnemyBullet(1, e.x + cosf(a) * 10.0f, e.y + sinf(a) * 10.0f,
                                     cosf(a) * bs, sinf(a) * bs, 5.0f, 1.0f);
                    if (g_floor >= 2 && rngInt(100) < 40) {
                        float a2 = a + 0.17f;
                        spawnEnemyBullet(1, e.x + cosf(a2) * 10.0f, e.y + sinf(a2) * 10.0f,
                                         cosf(a2) * bs, sinf(a2) * bs, 5.0f, 1.0f);
                    }
                    spawnParticle(PK_MUZZLE, e.x + cosf(a) * 12.0f, e.y + sinf(a) * 12.0f,
                                  0, 0, 0.05f, 14.0f, 0xFFFFFFFFu, 0);
                    e.timer = rngRange(1.3f, 2.0f) / (1.0f + f * 0.04f);
                    if (e.timer < 0.7f) e.timer = 0.7f;
                }
                break;
            }
            case ET_SPEAR: {
                if (e.phase == 1) {
                    e.stateTime -= dt;
                    float spd = 150.0f + f * 8.0f;
                    tryEnemyMove(e, e.chargeVx * spd * dt, e.chargeVy * spd * dt);
                    if (rngInt(100) < 30) {
                        spawnParticle(PK_PIXEL, e.x, e.y + 8.0f, -e.chargeVx * 20.0f, -e.chargeVy * 20.0f,
                                      0.2f, 2.5f, hexColor(0xCFD8E8), 0.0f);
                    }
                    if (e.stateTime <= 0.0f) {
                        e.phase = 0;
                        e.timer = rngRange(0.7f, 1.2f);
                    }
                } else {
                    tryEnemyMove(e, nx * 38.0f * dt, ny * 38.0f * dt);
                    e.timer -= dt;
                    if (e.timer <= 0.0f && dist < 210.0f && dist > 20.0f) {
                        e.phase = 1;
                        e.stateTime = 0.5f;
                        e.chargeVx = nx; e.chargeVy = ny;
                        spawnBurst(e.x, e.y, 5, hexColor(0xFFD0A0), 30.0f, 90.0f, 2.0f, 0.22f);
                    }
                }
                break;
            }
            case ET_BOAR: {
                if (e.phase == 2) {
                    e.stateTime -= dt;
                    float spd = 235.0f + f * 8.0f;
                    tryEnemyMove(e, e.chargeVx * spd * dt, e.chargeVy * spd * dt);
                    if (rngInt(100) < 40) {
                        spawnParticle(PK_PIXEL, e.x, e.y + 9.0f, -e.chargeVx * 25.0f, -e.chargeVy * 25.0f,
                                      0.22f, 3.0f, hexColor(0x9A7A5A), 0.0f);
                    }
                    if (e.stateTime <= 0.0f) {
                        e.phase = 0;
                        e.timer = rngRange(1.0f, 1.5f);
                    }
                } else if (e.phase == 1) {
                    e.stateTime -= dt;
                    if (e.stateTime <= 0.0f) {
                        e.phase = 2;
                        e.stateTime = 0.6f;
                        e.chargeVx = nx; e.chargeVy = ny;
                    }
                } else {
                    e.timer -= dt;
                    tryEnemyMove(e, nx * 28.0f * dt, ny * 28.0f * dt);
                    if (e.timer <= 0.0f && dist < 260.0f) {
                        e.phase = 1;
                        e.stateTime = 0.42f;
                        e.chargeVx = nx; e.chargeVy = ny;
                        spawnParticle(PK_RING, e.x, e.y, 0, 0, 0.25f, 30.0f, hexColor(0xFF6A4A, 200), 0);
                    }
                }
                break;
            }
            case ET_TURRET: {
                e.timer -= dt;
                if (e.timer <= 0.0f) {
                    int n = 8 + ((g_floor > 2) ? 2 : 0);
                    enemyFireRadial(e.x, e.y, n, 80.0f + f * 4.0f, e.anim, 5.0f, 1.0f, 1);
                    e.timer = maxf(1.6f, 2.7f - f * 0.1f);
                    spawnParticle(PK_RING, e.x, e.y, 0, 0, 0.3f, 30.0f, hexColor(0xFF6A4A, 200), 0);
                }
                break;
            }
            case ET_SHAMAN: {
                float vx = 0.0f, vy = 0.0f;
                float strafe = (e.phase & 1) ? 1.0f : -1.0f;
                if (dist < 100.0f) { vx = -nx; vy = -ny; }
                else if (dist > 175.0f) { vx = nx; vy = ny; }
                else { vx = -ny * strafe; vy = nx * strafe; }
                tryEnemyMove(e, vx * 40.0f * dt, vy * 40.0f * dt);
                e.timer -= dt;
                if (e.timer <= 0.0f && dist < 330.0f) {
                    enemyFireFan(e.x, e.y, ang, 5, 0.22f, 90.0f + f * 4.0f, 5.0f, 1.0f, 1);
                    spawnParticle(PK_SPARK, e.x, e.y, 0, 0, 0.15f, 20.0f, 0xFFFFFFFFu, 0);
                    e.timer = rngRange(1.9f, 2.6f);
                }
                break;
            }
            case ET_BOSS_SLIME: {
                e.timer -= dt;
                e.stateTime -= dt;
                if (!e.charging && e.stateTime <= 0.0f) {
                    e.charging = true;
                    e.stateTime = 0.36f;
                    e.chargeVx = nx * 140.0f;
                    e.chargeVy = ny * 140.0f;
                    spawnBurst(e.x, e.y + 16.0f, 8, hexColor(0x9AE66A), 30.0f, 100.0f, 3.0f, 0.3f);
                }
                if (e.charging) {
                    tryEnemyMove(e, e.chargeVx * dt, e.chargeVy * dt);
                    if (e.stateTime <= 0.0f) {
                        e.charging = false;
                        e.stateTime = rngRange(0.45f, 0.85f);
                        g_shake = maxf(g_shake, 0.16f);
                        spawnBurst(e.x, e.y + 18.0f, 10, hexColor(0x6AA84E), 30.0f, 110.0f, 3.0f, 0.3f);
                    }
                }
                if (e.timer <= 0.0f) {
                    float bs = 74.0f + f * 3.0f;
                    int pat = e.phase % 4;
                    if (pat == 0) {
                        int n = 14 + ((g_floor > 2) ? 4 : 0);
                        enemyFireRadial(e.x, e.y, n, bs, rngRange(0.0f, 6.2831853f), 6.0f, 1.0f, 3);
                    } else if (pat == 1) {
                        enemyFireFan(e.x, e.y, ang, 5, 0.18f, bs + 32.0f, 5.0f, 1.0f, 1);
                    } else if (pat == 2) {
                        enemyFireRadial(e.x, e.y, 10, bs * 0.9f, rngRange(0.0f, 6.2831853f), 6.0f, 1.0f, 3);
                        if (countRoomEnemies(e.room) < 3) {
                            Room &br = g_rooms[e.room];
                            float minX = (float)((br.x0 + 2) * TILE_SIZE);
                            float maxX = (float)((br.x0 + ROOM_FLOOR_W - 2) * TILE_SIZE);
                            float minY = (float)((br.y0 + 2) * TILE_SIZE);
                            float maxY = (float)((br.y0 + ROOM_FLOOR_H - 2) * TILE_SIZE);
                            for (int k = 0; k < 2; ++k) {
                                float sx = clampf(e.x + (k == 0 ? -46.0f : 46.0f), minX, maxX);
                                float sy = clampf(e.y + 24.0f, minY, maxY);
                                Enemy *add = spawnEnemy(k == 0 ? ET_SHOOTER : ET_SPEAR, sx, sy, e.room);
                                if (add) spawnParticle(PK_TELEPORT, sx, sy, 0, 0, 0.4f, 32.0f, 0xFFFFFFFFu, 0);
                            }
                        }
                    } else {
                        enemyFireRadial(e.x, e.y, 12, bs, 0.0f, 6.0f, 1.0f, 3);
                        enemyFireRadial(e.x, e.y, 12, bs * 0.72f, 0.26f, 6.0f, 1.0f, 3);
                    }
                    e.phase++;
                    e.timer = maxf(1.1f, 1.6f - f * 0.04f);
                    sfxTrigger(SFX_HIT);
                }
                break;
            }
            case ET_BOSS_KNIGHT: {
                if (e.charging) {
                    e.stateTime -= dt;
                    tryEnemyMove(e, e.chargeVx * dt, e.chargeVy * dt);
                    if (e.stateTime <= 0.0f) {
                        e.charging = false;
                        e.timer = 0.85f;
                        g_shake = maxf(g_shake, 0.2f);
                        spawnBurst(e.x, e.y, 8, hexColor(0xE8E0D0), 40.0f, 150.0f, 3.0f, 0.3f);
                    }
                } else {
                    e.timer -= dt;
                    float spd = 42.0f + f * 2.0f;
                    tryEnemyMove(e, nx * spd * dt, ny * spd * dt);
                    if (e.timer <= 0.0f) {
                        int pat = e.phase % 3;
                        float bs = 88.0f + f * 3.0f;
                        if (pat == 0) {
                            e.charging = true;
                            e.stateTime = 0.42f;
                            float cs = 270.0f + f * 10.0f;
                            e.chargeVx = nx * cs;
                            e.chargeVy = ny * cs;
                            spawnParticle(PK_RING, e.x, e.y, 0, 0, 0.3f, 50.0f, hexColor(0xFF6A4A, 200), 0);
                        } else if (pat == 1) {
                            int n = 16 + (g_floor < 5 ? g_floor : 5);
                            enemyFireRadial(e.x, e.y, n, bs, rngRange(0.0f, 6.2831853f), 6.0f, 1.0f, 3);
                            e.timer = 0.85f;
                        } else {
                            enemyFireFan(e.x, e.y, ang, 3, 0.22f, bs + 32.0f, 5.5f, 1.0f, 1);
                            enemyFireFan(e.x, e.y, ang, 3, 0.22f, bs + 12.0f, 5.5f, 1.0f, 1);
                            e.timer = 0.85f;
                        }
                        e.phase++;
                    }
                }
                break;
            }
            default: break;
        }

        if (!e.active) continue;

        /* Contact damage. */
        float cdx = p.x - e.x, cdy = p.y - e.y;
        float cr = e.radius + 7.0f;
        if (cdx * cdx + cdy * cdy <= cr * cr) {
            float dmg = 1.0f;
            if (e.type == ET_BOAR || e.type == ET_SPEAR) dmg = 2.0f;
            if (e.type == ET_BOSS_KNIGHT) dmg = 3.0f;
            else if (e.type == ET_BOSS_SLIME) dmg = 2.0f;
            damagePlayer(dmg, e.x, e.y);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Bullets update                                                      */
/* ------------------------------------------------------------------ */
static void updateBullets(float dt) {
    Player &p = g_player;
    for (int i = 0; i < MAX_BULLETS; ++i) {
        Bullet &b = g_bullets[i];
        if (!b.active) continue;
        b.life -= dt;
        if (b.life <= 0.0f) { b.active = 0; continue; }
        b.x += b.vx * dt;
        b.y += b.vy * dt;

        if (b.visual == 2 && rngInt(100) < 35) {
            spawnParticle(PK_FIRE, b.x + rngRange(-2.0f, 2.0f), b.y + rngRange(-2.0f, 2.0f),
                          -b.vx * 0.05f, -b.vy * 0.05f, 0.22f, 10.0f, 0xFFFFFFFFu, 0);
        }

        int tx = (int)floorf(b.x / (float)TILE_SIZE);
        int ty = (int)floorf(b.y / (float)TILE_SIZE);
        if (tileBlocked(tx, ty)) {
            if (b.fromPlayer) {
                spawnBurst(b.x, b.y, 3, b.visual == 2 ? hexColor(0xFF9A3A) : hexColor(0xFFE45A),
                           20.0f, 80.0f, 2.0f, 0.18f);
            }
            b.active = 0;
            continue;
        }

        if (b.fromPlayer) {
            bool consumed = false;
            for (int k = 0; k < MAX_BREAKABLES && !consumed; ++k) {
                Breakable &bk = g_breakables[k];
                if (!bk.active) continue;
                float ddx = bk.x - b.x, ddy = bk.y - b.y;
                float rr = b.radius + 9.0f;
                if (ddx * ddx + ddy * ddy <= rr * rr) {
                    hurtBreakable(bk, b.damage, b.crit, b.x - b.vx * 0.01f, b.y - b.vy * 0.01f);
                    b.active = 0;
                    consumed = true;
                }
            }
            if (consumed) continue;

            for (int k = 0; k < MAX_ENEMIES; ++k) {
                Enemy &e = g_enemies[k];
                if (!e.active) continue;
                float ddx = e.x - b.x, ddy = e.y - b.y;
                float rr = b.radius + e.radius;
                if (ddx * ddx + ddy * ddy > rr * rr) continue;
                hurtEnemy(e, b.damage, b.crit, b.x - b.vx * 0.01f, b.y - b.vy * 0.01f, 0.0f);
                if (b.burn > 0.0f && e.active) {
                    e.burnTime = maxf(e.burnTime, b.burn);
                    if (e.burnTick <= 0.0f) e.burnTick = 0.25f;
                }
                spawnBurst(b.x, b.y, 4, hexColor(0xFFE8B0), 30.0f, 110.0f, 2.0f, 0.2f);
                b.active = 0;
                break;
            }
        } else {
            float ddx = p.x - b.x, ddy = p.y - b.y;
            float rr = b.radius + 7.0f;
            if (ddx * ddx + ddy * ddy <= rr * rr) {
                if (damagePlayer(b.damage, b.x - b.vx * 0.02f, b.y - b.vy * 0.02f)) {
                    b.active = 0;
                    spawnBurst(b.x, b.y, 5, hexColor(0xFFC0A0), 30.0f, 110.0f, 2.5f, 0.22f);
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* Room waves and floor flow                                           */
/* ------------------------------------------------------------------ */
static void spawnWave(Room &r, int idx) {
    if (r.type == RT_BOSS) {
        int bossType = (g_floor % 2 == 1) ? ET_BOSS_SLIME : ET_BOSS_KNIGHT;
        float bx = r.cx, by = r.cy - 24.0f;
        Enemy *e = spawnEnemy(bossType, bx, by, idx);
        if (e) {
            spawnParticle(PK_TELEPORT, bx, by, 0, 0, 0.55f, 84.0f, 0xFFFFFFFFu, 0);
            spawnBurst(bx, by, 22, hexColor(0xB04AFF), 40.0f, 190.0f, 3.5f, 0.55f);
        }
        sfxTrigger(SFX_BOSS_ROAR);
        return;
    }
    int n = 2 + rngInt(2);
    if (r.wave > 0) n += 1;
    if (g_floor >= 2) n += 1;
    if (n > 6) n = 6;
    for (int k = 0; k < n; ++k) {
        float px = r.cx, py = r.cy;
        for (int attempt = 0; attempt < 20; ++attempt) {
            int tx = r.x0 + 2 + rngInt(ROOM_FLOOR_W - 4);
            int ty = r.y0 + 2 + rngInt(ROOM_FLOOR_H - 4);
            px = (float)(tx * TILE_SIZE + 8);
            py = (float)(ty * TILE_SIZE + 8);
            float ddx = px - g_player.x, ddy = py - g_player.y;
            if (ddx * ddx + ddy * ddy > 70.0f * 70.0f) break;
        }
        int roll = rngInt(100);
        int type;
        if (g_floor <= 1) {
            type = (roll < 45) ? ET_SHOOTER : ((roll < 80) ? ET_SPEAR : ET_BOAR);
        } else {
            if (roll < 25) type = ET_SHOOTER;
            else if (roll < 50) type = ET_SPEAR;
            else if (roll < 70) type = ET_BOAR;
            else if (roll < 86) type = ET_TURRET;
            else type = ET_SHAMAN;
        }
        Enemy *e = spawnEnemy(type, px, py, idx);
        if (e) {
            spawnParticle(PK_TELEPORT, px, py, 0, 0, 0.45f, 36.0f, 0xFFFFFFFFu, 0);
            spawnBurst(px, py, 7, hexColor(0xC88AFF), 30.0f, 120.0f, 2.5f, 0.3f);
        }
    }
    if (r.wave == 0) sfxTrigger(SFX_WAVE);
}

static void spawnClearChest(Room &r) {
    float bx = r.cx, by = r.cy;
    int wid = randomWeaponId();
    float minX = (float)((r.x0 + 2) * TILE_SIZE) + 8.0f;
    float maxX = (float)((r.x0 + ROOM_FLOOR_W - 2) * TILE_SIZE) - 8.0f;
    float minY = (float)((r.y0 + 2) * TILE_SIZE) + 8.0f;
    float maxY = (float)((r.y0 + ROOM_FLOOR_H - 2) * TILE_SIZE) - 8.0f;
    for (int attempt = 0; attempt < 16; ++attempt) {
        float dx = g_player.x - bx, dy = g_player.y - by;
        bool clash = (dx * dx + dy * dy < 36.0f * 36.0f);
        for (int k = 0; k < MAX_BREAKABLES && !clash; ++k) {
            if (!g_breakables[k].active) continue;
            float bdx = g_breakables[k].x - bx, bdy = g_breakables[k].y - by;
            if (bdx * bdx + bdy * bdy < 26.0f * 26.0f) clash = true;
        }
        if (!clash) break;
        float ang = rngRange(0.0f, 6.2831853f);
        float dist = 34.0f + rngRange(0.0f, 22.0f);
        bx = clampf(r.cx + cosf(ang) * dist, minX, maxX);
        by = clampf(r.cy + sinf(ang) * dist, minY, maxY);
    }
    spawnChest(bx, by, false, wid);
}

static void clearRoom(int idx) {
    Room &r = g_rooms[idx];
    if (r.state == RS_CLEARED) return;
    r.state = RS_CLEARED;
    sfxTrigger(SFX_DOOR);
    spawnParticle(PK_RING, r.cx, r.cy, 0, 0, 0.5f, 110.0f, hexColor(0xFFE070, 220), 0);
    if (r.type == RT_BOSS) {
        int ptx = (int)(r.cx / (float)TILE_SIZE);
        int pty = (int)(r.cy / (float)TILE_SIZE);
        if (inMap(ptx, pty)) g_tiles[pty][ptx] = T_PORTAL;
        sfxTrigger(SFX_LEVEL);
        g_shake = maxf(g_shake, 0.5f);
        spawnBurst(r.cx, r.cy, 26, hexColor(0x5FD0FF), 40.0f, 200.0f, 4.0f, 0.6f);
        spawnPickup(PK_HEART, r.cx + 24.0f, r.cy + 16.0f);
    } else if (r.type == RT_COMBAT) {
        spawnClearChest(r);
        spawnBurst(r.cx, r.cy, 12, hexColor(0xFFE8A0), 30.0f, 120.0f, 3.0f, 0.45f);
    }
}

static void enterRoom(int idx) {
    Room &r = g_rooms[idx];
    if (!r.exists) return;
    r.visited = 1;
    g_curRoom = idx;
    if (r.type == RT_COMBAT && r.state == RS_IDLE) {
        r.state = RS_ACTIVE;
        r.wave = 0;
        r.spawningWave = true;
        r.waveTimer = 0.35f;
        sfxTrigger(SFX_DOOR);
        g_shake = maxf(g_shake, 0.2f);
        spawnParticle(PK_RING, r.cx, r.cy, 0, 0, 0.5f, 120.0f, hexColor(0xFF6A4A, 200), 0);
    } else if (r.type == RT_BOSS && r.state == RS_IDLE) {
        r.state = RS_ACTIVE;
        r.wave = 0;
        r.spawningWave = true;
        r.waveTimer = 0.55f;
        sfxTrigger(SFX_DOOR);
        sfxTrigger(SFX_BOSS_ROAR);
        g_shake = 0.5f;
    }
}

static void updateRooms(float dt) {
    Player &p = g_player;
    int tx = (int)floorf(p.x / (float)TILE_SIZE);
    int ty = (int)floorf(p.y / (float)TILE_SIZE);
    int rid = -1;
    if (inMap(tx, ty)) {
        int r = g_roomMap[ty][tx];
        if (r >= 0 && g_tiles[ty][tx] != T_WALL) rid = r;
    }
    if (rid >= 0 && rid != g_curRoom) enterRoom(rid);

    for (int i = 0; i < ROOM_GRID * ROOM_GRID; ++i) {
        Room &r = g_rooms[i];
        if (!r.exists || r.state != RS_ACTIVE) continue;
        if (r.spawningWave) {
            r.waveTimer -= dt;
            if (r.waveTimer <= 0.0f) {
                r.spawningWave = false;
                spawnWave(r, i);
            }
        } else if (countRoomEnemies(i) == 0) {
            if (r.wave + 1 < r.wavesTotal) {
                r.wave++;
                r.spawningWave = true;
                r.waveTimer = 0.6f;
                sfxTrigger(SFX_WAVE);
            } else {
                clearRoom(i);
            }
        }
    }

    /* Portal to the next floor in the cleared boss room. */
    if (tileAt(tx, ty) == T_PORTAL) {
        float pcx = (float)(tx * TILE_SIZE + 8);
        float pcy = (float)(ty * TILE_SIZE + 8);
        float dx = p.x - pcx, dy = p.y - pcy;
        if (dx * dx + dy * dy < 9.0f * 9.0f) {
            goNextFloor();
        }
    }
}

static void updateParticles(float dt) {
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        Particle &pt = g_particles[i];
        if (!pt.active) continue;
        pt.life -= dt;
        if (pt.life <= 0.0f) { pt.active = 0; continue; }
        pt.x += pt.vx * dt;
        pt.y += pt.vy * dt;
        if (pt.gravity != 0.0f) {
            pt.vy += pt.gravity * dt;
            pt.vx *= expf(-1.5f * dt);
        }
    }
}

static void updateBeams(float dt) {
    for (int i = 0; i < MAX_BEAMS; ++i) {
        if (g_beams[i].active) {
            g_beams[i].life -= dt;
            if (g_beams[i].life <= 0.0f) g_beams[i].active = 0;
        }
    }
    for (int i = 0; i < MAX_SLASHES; ++i) {
        if (g_slashes[i].active) {
            g_slashes[i].life -= dt;
            if (g_slashes[i].life <= 0.0f) g_slashes[i].active = 0;
        }
    }
}

static void updateCamera(float dt) {
    Player &p = g_player;
    float tx = p.x + cosf(p.aimAngle) * 18.0f - 240.0f;
    float ty = p.y + sinf(p.aimAngle) * 10.0f - 136.0f;
    tx = clampf(tx, 0.0f, (float)(WORLD_W - 480));
    ty = clampf(ty, 0.0f, (float)(WORLD_H - 272));
    float k = 1.0f - expf(-dt * 8.0f);
    g_camX += (tx - g_camX) * k;
    g_camY += (ty - g_camY) * k;
    if (g_shake > 0.0f) {
        g_shake -= dt;
        if (g_shake < 0.0f) g_shake = 0.0f;
    }
}
