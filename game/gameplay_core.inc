/*
 * gameplay_core.inc - player, weapons, pickups, chests, breakables,
 * explosions, melee and interaction logic.
 */

static bool g_gameOver = false;
static float g_camX = 0.0f, g_camY = 0.0f;
static uint32_t g_prevButtons = 0;

static inline float minf(float a, float b) { return a < b ? a : b; }
static inline float maxf(float a, float b) { return a > b ? a : b; }
static inline float clampf(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }

static float angleDiff(float a, float b) {
    float d = a - b;
    while (d > 3.14159265f) d -= 6.2831853f;
    while (d < -3.14159265f) d += 6.2831853f;
    return d;
}

/* Particle kinds (renderer interprets these) */
enum ParticleKind {
    PK_PIXEL = 0, PK_SHELL, PK_SMOKE, PK_MUZZLE, PK_TELEPORT, PK_SPARK,
    PK_RING, PK_FLASH, PK_FIRE
};

/* ------------------------------------------------------------------ */
/* Player damage                                                       */
/* ------------------------------------------------------------------ */
static bool damagePlayer(float dmg, float srcX, float srcY) {
    Player &p = g_player;
    if (p.invuln > 0.0f || p.dodgeTimer > 0.0f || g_gameOver) return false;
    bool hadArmor = p.armor > 0.0f;
    if (p.armor > 0.0f) {
        float absorbed = minf(dmg, p.armor);
        p.armor -= absorbed;
        dmg -= absorbed;
    }
    if (dmg > 0.0f) p.hp -= dmg;
    p.armorDelay = 3.0f;
    p.invuln = 0.9f;
    p.hitFlash = 0.3f;
    g_shake = 0.32f;
    sfxTrigger(hadArmor && dmg <= 0.0f ? SFX_SHIELD_HIT : SFX_HURT);
    float dx = p.x - srcX, dy = p.y - srcY;
    float len = sqrtf(dx * dx + dy * dy);
    if (len > 0.01f) {
        float kx = dx / len * 9.0f, ky = dy / len * 9.0f;
        float nx = p.x + kx, ny = p.y + ky;
        /* knockback: only move if the destination is open */
        if (!circleBlocked(nx, p.y, 7.0f)) p.x = nx;
        if (!circleBlocked(p.x, ny, 7.0f)) p.y = ny;
    }
    if (p.hp <= 0.0f) {
        p.hp = 0.0f;
        g_gameOver = true;
        g_shake = 0.6f;
    }
    return true;
}

/* ------------------------------------------------------------------ */
/* Enemy health / death                                                */
/* ------------------------------------------------------------------ */
static void killEnemy(Enemy &e) {
    if (!e.active) return;
    e.active = 0;
    g_kills++;
    if (e.isBoss) {
        g_shake = 0.75f;
        spawnBurst(e.x, e.y, 34, hexColor(0xFFE070), 60.0f, 260.0f, 4.0f, 0.6f);
        spawnBurst(e.x, e.y, 18, hexColor(0xFFFFFF), 40.0f, 180.0f, 3.0f, 0.4f);
        spawnParticle(PK_RING, e.x, e.y, 0, 0, 0.55f, 150.0f, hexColor(0xFFD24A, 230), 0);
        spawnParticle(PK_RING, e.x, e.y, 0, 0, 0.8f, 210.0f, hexColor(0xFFFFFF, 180), 0);
        for (int i = 0; i < 14; ++i) spawnPickup(PK_COIN, e.x + rngRange(-18, 18), e.y + rngRange(-18, 18));
        for (int i = 0; i < 5; ++i) spawnPickup(PK_MANA, e.x + rngRange(-18, 18), e.y + rngRange(-18, 18));
        for (int i = 0; i < 2; ++i) spawnPickup(PK_HEART, e.x + rngRange(-14, 14), e.y + rngRange(-14, 14));
        sfxTrigger(SFX_EXPLODE);
    } else {
        spawnBurst(e.x, e.y, 10, hexColor(0xFFB060), 40.0f, 150.0f, 3.0f, 0.35f);
        spawnParticle(PK_SMOKE, e.x, e.y, 0, -10, 0.35f, 22.0f, 0xFFFFFFFFu, 0);
        int coinCount = 1 + rngInt(2) + (rngInt(100) < 25 ? 1 : 0);
        for (int i = 0; i < coinCount; ++i) spawnPickup(PK_COIN, e.x + rngRange(-6, 6), e.y + rngRange(-6, 6));
        if (rngInt(100) < 38) spawnPickup(PK_MANA, e.x + rngRange(-6, 6), e.y + rngRange(-6, 6));
        if (rngInt(100) < 9) spawnPickup(PK_HEART, e.x + rngRange(-6, 6), e.y + rngRange(-6, 6));
        sfxTrigger(SFX_ENEMY_DIE);
    }
}

static void hurtEnemy(Enemy &e, float dmg, bool crit, float srcX, float srcY, float knock) {
    if (!e.active) return;
    e.hp -= dmg;
    e.hitFlash = 0.12f;
    float dx = e.x - srcX, dy = e.y - srcY;
    float len = sqrtf(dx * dx + dy * dy) + 0.001f;
    if (!e.isBoss && knock > 0.0f) {
        e.knockX += dx / len * knock;
        e.knockY += dy / len * knock;
    }
    sfxTrigger(crit ? SFX_CRIT : SFX_HIT);
    spawnBurst(e.x, e.y, crit ? 6 : 3,
               crit ? hexColor(0xFFF08A) : hexColor(0xFFD0A0),
               40.0f, crit ? 150.0f : 110.0f, crit ? 3.0f : 2.0f, 0.22f);
    if (e.hp <= 0.0f) killEnemy(e);
}

/* ------------------------------------------------------------------ */
/* Breakables: barrels and crates                                      */
/* ------------------------------------------------------------------ */
static void hurtBreakable(Breakable &b, float dmg, bool crit, float srcX, float srcY);
static void explodeBarrelAt(float x, float y);

static void destroyBreakable(Breakable &b, bool silent) {
    if (!b.active) return;
    b.active = 0;
    spawnBurst(b.x, b.y, 9, hexColor(0xB07A42), 30.0f, 130.0f, 3.0f, 0.4f);
    if (rngInt(100) < 40) spawnPickup(PK_COIN, b.x, b.y);
    if (rngInt(100) < 18) spawnPickup(PK_MANA, b.x, b.y);
    if (!silent) sfxTrigger(SFX_HIT);
}

static void triggerBarrel(Breakable &b) {
    if (b.exploding) return;
    b.exploding = 1;
    b.fuse = 0.12f;
}

static void explodeBarrelAt(float x, float y) {
    g_shake = maxf(g_shake, 0.5f);
    sfxTrigger(SFX_EXPLODE);
    spawnParticle(PK_RING, x, y, 0, 0, 0.35f, 120.0f, hexColor(0xFFB03A, 230), 0);
    spawnParticle(PK_RING, x, y, 0, 0, 0.55f, 80.0f, hexColor(0xFFFFFF, 200), 0);
    spawnParticle(PK_FLASH, x, y, 0, 0, 0.25f, 96.0f, 0xFFFFFFFFu, 0);
    spawnBurst(x, y, 20, hexColor(0xFF8A2A), 50.0f, 230.0f, 4.0f, 0.5f);
    spawnBurst(x, y, 10, hexColor(0xFFE45A), 30.0f, 170.0f, 3.0f, 0.4f);

    float radius = 56.0f;
    float dmg = 14.0f + (float)g_floor * 1.5f;
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Enemy &e = g_enemies[i];
        if (!e.active) continue;
        float dx = e.x - x, dy = e.y - y;
        if (dx * dx + dy * dy <= (radius + e.radius) * (radius + e.radius)) {
            hurtEnemy(e, dmg, false, x, y, 240.0f);
        }
    }
    for (int i = 0; i < MAX_BREAKABLES; ++i) {
        Breakable &b = g_breakables[i];
        if (!b.active) continue;
        float dx = b.x - x, dy = b.y - y;
        if (dx * dx + dy * dy > (radius + 6.0f) * (radius + 6.0f)) continue;
        if (b.kind == BK_BARREL) {
            if (!b.exploding) { b.exploding = 1; b.fuse = rngRange(0.06f, 0.16f); }
        } else {
            hurtBreakable(b, 99.0f, false, x, y);
        }
    }
    float pdx = g_player.x - x, pdy = g_player.y - y;
    if (pdx * pdx + pdy * pdy <= radius * radius) {
        damagePlayer(2.0f, x, y);
    }
}

static void hurtBreakable(Breakable &b, float dmg, bool crit, float srcX, float srcY) {
    if (!b.active || b.exploding) return;
    b.hp -= (int)(dmg + 0.5f);
    b.hitFlash = 0.1f;
    spawnBurst(b.x, b.y, 3, hexColor(0xE0C090), 25.0f, 80.0f, 2.0f, 0.2f);
    if (b.hp <= 0) {
        if (b.kind == BK_BARREL) triggerBarrel(b);
        else destroyBreakable(b, false);
    }
}

static void updateBreakables(float dt) {
    for (int i = 0; i < MAX_BREAKABLES; ++i) {
        Breakable &b = g_breakables[i];
        if (!b.active) continue;
        if (b.hitFlash > 0.0f) b.hitFlash -= dt;
        if (b.exploding) {
            b.fuse -= dt;
            if (b.fuse <= 0.0f) {
                float bx = b.x, by = b.y;
                b.active = 0;
                explodeBarrelAt(bx, by);
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* Melee arc helper (sword swings, punches)                            */
/* ------------------------------------------------------------------ */
static void applyMeleeArc(float cx, float cy, float angle, float radius, float halfArc,
                          float dmg, bool crit, bool destroyEnemyBullets, bool hitBreakables) {
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Enemy &e = g_enemies[i];
        if (!e.active) continue;
        float dx = e.x - cx, dy = e.y - cy;
        float d = sqrtf(dx * dx + dy * dy);
        if (d > radius + e.radius) continue;
        if (d > 8.0f && fabsf(angleDiff(atan2f(dy, dx), angle)) > halfArc) continue;
        hurtEnemy(e, dmg, crit, cx, cy, crit ? 280.0f : 180.0f);
    }
    if (hitBreakables) {
        for (int i = 0; i < MAX_BREAKABLES; ++i) {
            Breakable &b = g_breakables[i];
            if (!b.active) continue;
            float dx = b.x - cx, dy = b.y - cy;
            float d = sqrtf(dx * dx + dy * dy);
            if (d > radius + 9.0f) continue;
            if (d > 10.0f && fabsf(angleDiff(atan2f(dy, dx), angle)) > halfArc + 0.15f) continue;
            hurtBreakable(b, dmg, crit, cx, cy);
        }
    }
    if (destroyEnemyBullets) {
        for (int i = 0; i < MAX_BULLETS; ++i) {
            Bullet &b = g_bullets[i];
            if (!b.active || b.fromPlayer) continue;
            float dx = b.x - cx, dy = b.y - cy;
            float d = sqrtf(dx * dx + dy * dy);
            if (d > radius + 6.0f) continue;
            if (d > 10.0f && fabsf(angleDiff(atan2f(dy, dx), angle)) > halfArc + 0.3f) continue;
            b.active = 0;
            spawnBurst(b.x, b.y, 4, hexColor(0xFFD8A0), 30.0f, 110.0f, 2.0f, 0.2f);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Weapon firing                                                       */
/* ------------------------------------------------------------------ */
static bool rayHitsWallAt(float x, float y) {
    int tx = (int)floorf(x / (float)TILE_SIZE);
    int ty = (int)floorf(y / (float)TILE_SIZE);
    if (!inMap(tx, ty)) return true;
    uint8_t t = g_tiles[ty][tx];
    if (t == T_WALL || t == T_VOID) return true;
    if (t == T_GATE && isGateLockedTile(tx, ty)) return true;
    return false;
}

static void fireWeaponImpl(int wid, float angle, bool offhand, bool crit) {
    Player &p = g_player;
    const WeaponDef &def = kWeapons[wid];
    float perp = offhand ? -5.0f : 5.0f;
    float hx = p.x + cosf(angle) * 11.0f - sinf(angle) * perp;
    float hy = p.y + sinf(angle) * 11.0f + cosf(angle) * perp;
    float dmg = def.damage * (crit ? 2.0f : 1.0f);
    float ca = cosf(angle), sa = sinf(angle);

    switch (wid) {
        case W_PISTOL: {
            float a = angle + rngRange(-def.spread, def.spread);
            spawnBullet(true, 0, hx, hy, cosf(a) * def.speed, sinf(a) * def.speed,
                        4.0f, dmg, def.life, 0.0f, crit);
            spawnParticle(PK_MUZZLE, hx + ca * 5.0f, hy + sa * 5.0f, 0, 0, 0.06f,
                          crit ? 24.0f : 18.0f, 0xFFFFFFFFu, 0);
            break;
        }
        case W_AK: {
            float a = angle + rngRange(-def.spread, def.spread);
            spawnBullet(true, 0, hx, hy, cosf(a) * def.speed, sinf(a) * def.speed,
                        3.5f, dmg, def.life, 0.0f, crit);
            spawnParticle(PK_MUZZLE, hx + ca * 6.0f, hy + sa * 6.0f, 0, 0, 0.05f, 16.0f, 0xFFFFFFFFu, 0);
            /* eject a yellow shell casing sideways */
            float sx = -sa * (offhand ? -1.0f : 1.0f);
            float sy = ca * (offhand ? -1.0f : 1.0f);
            spawnParticle(PK_SHELL, p.x + ca * 4.0f, p.y + sa * 4.0f,
                          sx * rngRange(35.0f, 70.0f) - ca * 20.0f,
                          sy * rngRange(35.0f, 70.0f) - sa * 20.0f,
                          0.5f, 3.0f, hexColor(0xFFD24A), 240.0f);
            break;
        }
        case W_SHOTGUN: {
            for (int i = 0; i < def.pellets; ++i) {
                float t = (def.pellets > 1) ? ((float)i / (float)(def.pellets - 1) * 2.0f - 1.0f) : 0.0f;
                float a = angle + t * def.spread + rngRange(-0.035f, 0.035f);
                float spd = def.speed * rngRange(0.85f, 1.1f);
                spawnBullet(true, 0, hx, hy, cosf(a) * spd, sinf(a) * spd,
                            3.5f, dmg, def.life * rngRange(0.8f, 1.1f), 0.0f, crit);
            }
            spawnParticle(PK_MUZZLE, hx + ca * 8.0f, hy + sa * 8.0f, 0, 0, 0.09f, 30.0f, 0xFFFFFFFFu, 0);
            spawnParticle(PK_SMOKE, hx + ca * 8.0f, hy + sa * 8.0f, ca * 25.0f, sa * 25.0f,
                          0.35f, 16.0f, 0xFFFFFFFFu, 0);
            {
                float sx = -sa * (offhand ? -1.0f : 1.0f);
                float sy = ca * (offhand ? -1.0f : 1.0f);
                spawnParticle(PK_SHELL, p.x, p.y, sx * rngRange(50.0f, 90.0f), sy * rngRange(50.0f, 90.0f),
                              0.55f, 4.0f, hexColor(0xD83A3A), 260.0f);
            }
            break;
        }
        case W_LASER: {
            /* Instant beam through the room until a wall is reached. */
            float maxDist = 520.0f;
            float stepLen = 3.0f;
            float endX = hx, endY = hy;
            for (float d = 0.0f; d <= maxDist; d += stepLen) {
                float tx = hx + ca * d, ty = hy + sa * d;
                if (rayHitsWallAt(tx, ty)) break;
                endX = tx; endY = ty;
            }
            float len = maxf(1.0f, sqrtf((endX - hx) * (endX - hx) + (endY - hy) * (endY - hy)));
            float ux = (endX - hx) / len, uy = (endY - hy) / len;
            for (int i = 0; i < MAX_ENEMIES; ++i) {
                Enemy &e = g_enemies[i];
                if (!e.active) continue;
                float rx = e.x - hx, ry = e.y - hy;
                float proj = rx * ux + ry * uy;
                if (proj < -e.radius || proj > len + e.radius) continue;
                float px = rx - ux * proj, py = ry - uy * proj;
                float perpDist = sqrtf(px * px + py * py);
                if (perpDist <= e.radius + 6.0f) {
                    hurtEnemy(e, dmg, crit, hx, hy, 0.0f);
                }
            }
            for (int i = 0; i < MAX_BREAKABLES; ++i) {
                Breakable &b = g_breakables[i];
                if (!b.active) continue;
                float rx = b.x - hx, ry = b.y - hy;
                float proj = rx * ux + ry * uy;
                if (proj < 0.0f || proj > len) continue;
                float px = rx - ux * proj, py = ry - uy * proj;
                if (px * px + py * py <= 12.0f * 12.0f) hurtBreakable(b, dmg, crit, hx, hy);
            }
            spawnBeam(hx, hy, endX, endY, crit ? 12.0f : 9.0f, 0.14f, hexColor(0x3FB8FF, 220));
            spawnBeam(hx, hy, endX, endY, crit ? 5.0f : 3.5f, 0.14f, hexColor(0xFFFFFF, 255));
            spawnBurst(endX, endY, 6, hexColor(0x9FE4FF), 30.0f, 120.0f, 2.5f, 0.22f);
            spawnParticle(PK_FLASH, hx, hy, 0, 0, 0.10f, 20.0f, 0xFFFFFFFFu, 0);
            break;
        }
        case W_SWORD: {
            float r = 52.0f + (crit ? 8.0f : 0.0f);
            float arc = 1.25f;
            applyMeleeArc(p.x, p.y, angle, r, arc, dmg, crit, true, true);
            spawnSlash(p.x, p.y, angle, r, arc, 0.20f,
                       crit ? hexColor(0xFFE45A) : hexColor(0xB8F0FF), crit);
            spawnParticle(PK_SPARK, p.x + ca * 36.0f, p.y + sa * 36.0f, 0, 0, 0.12f, 16.0f, 0xFFFFFFFFu, 0);
            break;
        }
        case W_STAFF: {
            for (int i = 0; i < def.pellets; ++i) {
                float t = (def.pellets > 1) ? ((float)i / (float)(def.pellets - 1) * 2.0f - 1.0f) : 0.0f;
                float a = angle + t * def.spread + rngRange(-0.04f, 0.04f);
                float spd = def.speed * rngRange(0.9f, 1.15f);
                spawnBullet(true, 2, hx, hy, cosf(a) * spd, sinf(a) * spd,
                            6.0f, dmg, def.life, 2.5f, crit);
            }
            spawnParticle(PK_MUZZLE, hx + ca * 5.0f, hy + sa * 5.0f, 0, 0, 0.08f, 20.0f, 0xFFFFFFFFu, 0);
            spawnParticle(PK_FIRE, hx, hy, ca * 20.0f, sa * 20.0f, 0.22f, 18.0f, 0xFFFFFFFFu, 0);
            break;
        }
        default: break;
    }
    (void)perp;
}

static void playerPunch() {
    Player &p = g_player;
    if (p.punchCooldown > 0.0f) return;
    p.punchCooldown = 0.3f;
    float ang = p.aimAngle;
    applyMeleeArc(p.x, p.y, ang, 26.0f, 1.35f, 2.0f, false, true, true);
    spawnSlash(p.x, p.y, ang, 25.0f, 1.2f, 0.12f, hexColor(0xFFFFFF), false);
    sfxTrigger(SFX_PUNCH);
}

static void playerTryFire() {
    Player &p = g_player;
    if (p.fireCooldown > 0.0f || p.dodgeTimer > 0.0f) return;
    int wid = p.weapons[p.curWeapon];
    if (wid < 0 || wid >= WEAPON_COUNT) { playerPunch(); return; }
    const WeaponDef &def = kWeapons[wid];
    if (p.energy < (float)def.cost) {
        sfxTrigger(SFX_EMPTY);
        p.fireCooldown = 0.18f;
        return;
    }
    p.energy -= (float)def.cost;
    bool crit = p.critNext;
    if (crit) {
        p.critNext = false;
        p.critFlash = 0.45f;
    }
    float ang = p.aimAngle;
    fireWeaponImpl(wid, ang, false, crit);
    if (p.dualTimer > 0.0f) fireWeaponImpl(wid, ang, true, crit);
    p.fireCooldown = def.interval * (p.dualTimer > 0.0f ? 0.85f : 1.0f);

    switch (wid) {
        case W_PISTOL: sfxTrigger(SFX_PISTOL); if (crit) sfxTrigger(SFX_CRIT); break;
        case W_AK: sfxTrigger(SFX_AK); if (crit) sfxTrigger(SFX_CRIT); break;
        case W_SHOTGUN: sfxTrigger(SFX_SHOTGUN); break;
        case W_LASER: sfxTrigger(SFX_LASER); break;
        case W_SWORD: sfxTrigger(SFX_SLASH); if (crit) sfxTrigger(SFX_CRIT); break;
        case W_STAFF: sfxTrigger(SFX_FLAME); break;
        default: break;
    }
}

/* ------------------------------------------------------------------ */
/* Player movement / collision                                         */
/* ------------------------------------------------------------------ */
static bool playerBlockedAt(float x, float y, float r) {
    if (circleBlocked(x, y, r)) return true;
    for (int i = 0; i < MAX_BREAKABLES; ++i) {
        Breakable &b = g_breakables[i];
        if (!b.active) continue;
        float dx = b.x - x, dy = b.y - y;
        float rr = r + 8.0f;
        if (dx * dx + dy * dy < rr * rr) return true;
    }
    for (int i = 0; i < MAX_CHESTS; ++i) {
        Chest &c = g_chests[i];
        if (!c.active || c.open) continue;
        float dx = c.x - x, dy = c.y - y;
        float rr = r + 9.0f;
        if (dx * dx + dy * dy < rr * rr) return true;
    }
    return false;
}

static void tryMovePlayer(float dx, float dy) {
    Player &p = g_player;
    if (!playerBlockedAt(p.x + dx, p.y, 7.0f)) p.x += dx;
    if (!playerBlockedAt(p.x, p.y + dy, 7.0f)) p.y += dy;
}

/* ------------------------------------------------------------------ */
/* Chests and pickups                                                  */
/* ------------------------------------------------------------------ */
static void openChest(Chest &c) {
    if (!c.active || c.open) return;
    c.open = 1;
    c.openTimer = 0.4f;
    sfxTrigger(SFX_CHEST);
    spawnBurst(c.x, c.y - 4.0f, 12, c.golden ? hexColor(0xFFE27A) : hexColor(0xFFD890),
               30.0f, 120.0f, 3.0f, 0.45f);
    spawnParticle(PK_RING, c.x, c.y, 0, 0, 0.4f, 60.0f, hexColor(0xFFF2B0, 220), 0);
    bool potion = (!c.golden) && (rngInt(100) < 25);
    if (potion) {
        spawnPickup(PK_POTION, c.x, c.y - 4.0f, -1, 1);
    } else {
        int wid = c.weaponId;
        if (wid < 0 || wid >= WEAPON_COUNT) wid = randomWeaponId();
        spawnPickup(PK_WEAPON, c.x, c.y - 4.0f, wid, 1);
    }
}

static void updateChests(float dt) {
    for (int i = 0; i < MAX_CHESTS; ++i) {
        Chest &c = g_chests[i];
        if (!c.active) continue;
        if (c.open && c.openTimer > 0.0f) c.openTimer -= dt;
    }
}

static void collectPickup(Pickup &pk) {
    Player &p = g_player;
    pk.active = 0;
    switch (pk.type) {
        case PK_COIN:
            g_coins += pk.amount;
            sfxTrigger(SFX_COIN);
            spawnBurst(pk.x, pk.y, 3, hexColor(0xFFE070), 20.0f, 70.0f, 2.0f, 0.22f);
            break;
        case PK_MANA:
            p.energy = minf(p.maxEnergy, p.energy + 8.0f * (float)pk.amount);
            sfxTrigger(SFX_MANA);
            spawnBurst(pk.x, pk.y, 4, hexColor(0x7FD0FF), 20.0f, 80.0f, 2.0f, 0.25f);
            break;
        case PK_HEART:
            p.hp = minf(p.maxHp, p.hp + 2.0f);
            sfxTrigger(SFX_HEART);
            spawnBurst(pk.x, pk.y, 5, hexColor(0xFF7A8A), 20.0f, 90.0f, 2.5f, 0.3f);
            break;
        case PK_POTION:
            p.hp = minf(p.maxHp, p.hp + 3.0f);
            p.energy = minf(p.maxEnergy, p.energy + 25.0f);
            sfxTrigger(SFX_HEART);
            spawnBurst(pk.x, pk.y, 8, hexColor(0xFF9AC8), 25.0f, 110.0f, 3.0f, 0.35f);
            break;
        default: break;
    }
}

static void updatePickups(float dt) {
    Player &p = g_player;
    for (int i = 0; i < MAX_PICKUPS; ++i) {
        Pickup &pk = g_pickups[i];
        if (!pk.active) continue;
        pk.age += dt;
        if (pk.type != PK_WEAPON) pk.life -= dt;
        if (pk.life <= 0.0f) { pk.active = 0; continue; }

        float dx = p.x - pk.x, dy = p.y - pk.y;
        float dist = sqrtf(dx * dx + dy * dy);
        bool canMagnet = (pk.type != PK_WEAPON) && pk.age > 0.22f && p.dodgeTimer <= 0.0f;
        if (canMagnet && dist < 96.0f && dist > 0.001f) {
            float pull = 760.0f;
            pk.vx += dx / dist * pull * dt;
            pk.vy += dy / dist * pull * dt;
            float spd = sqrtf(pk.vx * pk.vx + pk.vy * pk.vy);
            if (spd > 260.0f) { pk.vx = pk.vx / spd * 260.0f; pk.vy = pk.vy / spd * 260.0f; }
        } else {
            float friction = expf(-3.2f * dt);
            pk.vx *= friction; pk.vy *= friction;
        }
        float nx = pk.x + pk.vx * dt;
        float ny = pk.y + pk.vy * dt;
        if (circleBlocked(nx, pk.y, 3.0f)) { pk.vx = -pk.vx * 0.4f; nx = pk.x; }
        if (circleBlocked(nx, ny, 3.0f)) { pk.vy = -pk.vy * 0.4f; ny = pk.y; }
        pk.x = nx; pk.y = ny;

        if (canMagnet && dist < 13.0f) {
            collectPickup(pk);
        }
    }
}

static void interactSquare() {
    Player &p = g_player;
    if (p.interactCooldown > 0.0f) return;
    int best = -1;
    float bestD = 32.0f;
    for (int i = 0; i < MAX_CHESTS; ++i) {
        Chest &c = g_chests[i];
        if (!c.active || c.open) continue;
        float dx = c.x - p.x, dy = c.y - p.y;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < bestD) { bestD = d; best = i; }
    }
    if (best >= 0) {
        openChest(g_chests[best]);
        p.interactCooldown = 0.25f;
        return;
    }
    best = -1;
    bestD = 28.0f;
    for (int i = 0; i < MAX_PICKUPS; ++i) {
        Pickup &pk = g_pickups[i];
        if (!pk.active || pk.type != PK_WEAPON) continue;
        float dx = pk.x - p.x, dy = pk.y - p.y;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < bestD) { bestD = d; best = i; }
    }
    if (best >= 0) {
        Pickup &pk = g_pickups[best];
        int old = p.weapons[p.curWeapon];
        p.weapons[p.curWeapon] = pk.weaponId;
        pk.weaponId = (int16_t)old;
        if (old < 0) pk.active = 0;
        pk.age = 0.0f;
        sfxTrigger(SFX_PICKUP);
        spawnBurst(pk.x, pk.y, 6, hexColor(0xFFE8A0), 20.0f, 90.0f, 2.5f, 0.3f);
        p.interactCooldown = 0.25f;
        return;
    }
    playerPunch();
    p.interactCooldown = 0.2f;
}

/* ------------------------------------------------------------------ */
/* Player skills                                                       */
/* ------------------------------------------------------------------ */
static void activateSkill() {
    Player &p = g_player;
    if (p.skillCooldown > 0.0f || p.dodgeTimer > 0.0f) return;
    if (p.character == 0) {
        /* Knight: Dual Wield for 5 seconds */
        p.dualTimer = 5.0f;
        p.skillCooldown = p.skillMaxCooldown;
        p.skillFlash = 0.6f;
        sfxTrigger(SFX_SKILL);
        spawnBurst(p.x, p.y, 14, hexColor(0xFFE070), 40.0f, 150.0f, 3.0f, 0.5f);
        spawnParticle(PK_RING, p.x, p.y, 0, 0, 0.4f, 48.0f, hexColor(0xFFE070, 220), 0);
    } else {
        /* Rogue: Dodge Roll with i-frames + guaranteed critical hit */
        float ax = p.moveX, ay = p.moveY;
        if (fabsf(ax) < 0.01f && fabsf(ay) < 0.01f) {
            ax = (float)p.facing; ay = 0.0f;
        } else {
            float l = sqrtf(ax * ax + ay * ay);
            ax /= l; ay /= l;
        }
        p.dodgeAngle = atan2f(ay, ax);
        p.dodgeTimer = 0.30f;
        p.invuln = maxf(p.invuln, 0.45f);
        p.critNext = true;
        p.skillCooldown = p.skillMaxCooldown;
        p.skillFlash = 0.6f;
        sfxTrigger(SFX_DASH);
        spawnBurst(p.x, p.y, 10, hexColor(0xCFD8E8), 30.0f, 130.0f, 3.0f, 0.35f);
    }
}

/* ------------------------------------------------------------------ */
/* Player update                                                       */
/* ------------------------------------------------------------------ */
static void updatePlayer(float dt, const SceCtrlData &pad) {
    Player &p = g_player;
    if (g_gameOver) return;

    if (p.fireCooldown > 0.0f) p.fireCooldown -= dt;
    if (p.punchCooldown > 0.0f) p.punchCooldown -= dt;
    if (p.interactCooldown > 0.0f) p.interactCooldown -= dt;
    if (p.invuln > 0.0f) p.invuln -= dt;
    if (p.hitFlash > 0.0f) p.hitFlash -= dt;
    if (p.critFlash > 0.0f) p.critFlash -= dt;
    if (p.skillFlash > 0.0f) p.skillFlash -= dt;
    if (p.skillCooldown > 0.0f) p.skillCooldown -= dt;
    if (p.armorDelay > 0.0f) p.armorDelay -= dt;
    else if (p.armor < p.maxArmor) p.armor = minf(p.maxArmor, p.armor + dt * 1.3f);
    if (p.energy < p.maxEnergy) p.energy = minf(p.maxEnergy, p.energy + dt * 1.6f);
    if (p.dualTimer > 0.0f) {
        p.dualTimer -= dt;
        if (p.dualTimer <= 0.0f) {
            p.dualTimer = 0.0f;
            spawnBurst(p.x, p.y, 10, hexColor(0xFFE070), 30.0f, 110.0f, 2.5f, 0.35f);
        }
    }

    /* Read movement input: analog stick plus D-pad. */
    float mx = ((float)pad.Lx - 128.0f) / 110.0f;
    float my = ((float)pad.Ly - 128.0f) / 110.0f;
    if (fabsf(mx) < 0.22f) mx = 0.0f;
    if (fabsf(my) < 0.22f) my = 0.0f;
    if (pad.Buttons & PSP_CTRL_LEFT) mx = -1.0f;
    if (pad.Buttons & PSP_CTRL_RIGHT) mx = 1.0f;
    if (pad.Buttons & PSP_CTRL_UP) my = -1.0f;
    if (pad.Buttons & PSP_CTRL_DOWN) my = 1.0f;
    float mlen = sqrtf(mx * mx + my * my);
    if (mlen > 1.0f) { mx /= mlen; my /= mlen; }
    if (mlen > 0.01f) { p.moveX = mx; p.moveY = my; }

    /* Button edge detection (Square / Triangle / Circle). */
    uint32_t pressed = pad.Buttons & ~g_prevButtons;
    g_prevButtons = pad.Buttons;

    /* Aiming: auto-target the nearest enemy, otherwise facing/move dir. */
    Enemy *target = 0;
    float bestD = 320.0f;
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Enemy &e = g_enemies[i];
        if (!e.active) continue;
        float dx = e.x - p.x, dy = e.y - p.y;
        float d = sqrtf(dx * dx + dy * dy);
        if (d < bestD) { bestD = d; target = &e; }
    }
    if (target) {
        p.aimAngle = atan2f(target->y - p.y, target->x - p.x);
    } else if (mlen > 0.01f) {
        p.aimAngle = atan2f(my, mx);
    } else {
        p.aimAngle = (p.facing > 0) ? 0.0f : 3.14159265f;
    }
    if (mlen > 0.01f) {
        if (mx > 0.25f) p.facing = 1;
        if (mx < -0.25f) p.facing = -1;
    }

    if (p.dodgeTimer > 0.0f) {
        p.dodgeTimer -= dt;
        p.moving = false;
        float spd = 310.0f;
        tryMovePlayer(cosf(p.dodgeAngle) * spd * dt, sinf(p.dodgeAngle) * spd * dt);
        p.animTime += dt * 18.0f;
        if (rngInt(100) < 55) {
            spawnParticle(PK_SMOKE, p.x - cosf(p.dodgeAngle) * 6.0f, p.y - sinf(p.dodgeAngle) * 6.0f,
                          -cosf(p.dodgeAngle) * 20.0f, -sinf(p.dodgeAngle) * 20.0f,
                          0.25f, 14.0f, 0xFFFFFFFFu, 0);
        }
        if (p.dodgeTimer <= 0.0f) {
            p.dodgeTimer = 0.0f;
            spawnBurst(p.x, p.y, 6, hexColor(0xFFFFFF), 20.0f, 80.0f, 2.0f, 0.2f);
        }
    } else {
        float speed = (p.character == 0) ? 132.0f : 144.0f;
        tryMovePlayer(mx * speed * dt, my * speed * dt);
        p.moving = (mlen > 0.05f);
        if (p.moving) p.animTime += dt * 10.0f;
    }

    if (pressed & PSP_CTRL_CIRCLE) activateSkill();
    if (pressed & PSP_CTRL_TRIANGLE) {
        int other = 1 - p.curWeapon;
        if (p.weapons[other] >= 0) {
            p.curWeapon = other;
            p.fireCooldown = maxf(p.fireCooldown, 0.12f);
            sfxTrigger(SFX_PICKUP);
        }
    }
    if (pressed & PSP_CTRL_SQUARE) interactSquare();
    if (pad.Buttons & PSP_CTRL_CROSS) playerTryFire();

    /* Spike trap tiles in the corridors. */
    int ptx = (int)floorf(p.x / (float)TILE_SIZE);
    int pty = (int)floorf(p.y / (float)TILE_SIZE);
    if (tileAt(ptx, pty) == T_SPIKE && spikesExtended()) {
        bool hurt = damagePlayer(1.0f, p.x, p.y - 8.0f);
        if (hurt) sfxTrigger(SFX_SPIKE);
    }
}
