/*
 * render.inc - world rendering, pixel-art sprites, HUD, minimap, title.
 */

static float g_renderShakeX = 0.0f, g_renderShakeY = 0.0f;

static inline float scrX(float worldX) { return worldX - g_camX + g_renderShakeX; }
static inline float scrY(float worldY) { return worldY - g_camY + g_renderShakeY; }

static void drawSpriteRotScaled(RegionId id, float px, float py, float angle,
                                float scale, float pivotTexX, float pivotTexY,
                                uint32_t color = 0xFFFFFFFF, bool flipX = false) {
    const TexRegion &r = g_regions[id];
    float lx0 = -pivotTexX * scale;
    float ly0 = -pivotTexY * scale;
    float lx1 = ((float)r.w - pivotTexX) * scale;
    float ly1 = ((float)r.h - pivotTexY) * scale;
    drawSpriteRotRect(id, px, py, angle, lx0, ly0, lx1, ly1, color, flipX);
}

static void drawWedgeArc(float cx, float cy, float a0, float a1, float r0, float r1, uint32_t color) {
    float u = invAtlas(255.5f), v = invAtlas(255.5f);
    int segs = 10;
    for (int i = 0; i < segs; ++i) {
        float t0 = a0 + (a1 - a0) * (float)i / (float)segs;
        float t1 = a0 + (a1 - a0) * (float)(i + 1) / (float)segs;
        float c0 = cosf(t0), s0 = sinf(t0);
        float c1 = cosf(t1), s1 = sinf(t1);
        float ix0 = cx + c0 * r0, iy0 = cy + s0 * r0;
        float ox0 = cx + c0 * r1, oy0 = cy + s0 * r1;
        float ox1 = cx + c1 * r1, oy1 = cy + s1 * r1;
        float ix1 = cx + c1 * r0, iy1 = cy + s1 * r0;
        pushQuadUV(u, v, u, v, color, ix0, iy0, ox0, oy0, ox1, oy1, ix1, iy1);
    }
}

/* ------------------------------------------------------------------ */
/* Enemy drawing helpers                                               */
/* ------------------------------------------------------------------ */
static void drawEnemySprite(Enemy &e) {
    float x = scrX(e.x), y = scrY(e.y);
    float bob = (e.type == ET_BOSS_SLIME || e.type == ET_BOSS_KNIGHT) ? 0.0f
                : sinf(e.anim * 8.0f) * 1.2f;
    int frame = ((int)(e.anim * 6.0f)) & 1;
    bool flip = (g_player.x < e.x);
    float scale = 1.0f;
    RegionId region = REG_GOBLIN_SHOOTER0;
    float drawW = 16.0f, drawH = 16.0f;

    switch (e.type) {
        case ET_SHOOTER:
            region = frame ? REG_GOBLIN_SHOOTER1 : REG_GOBLIN_SHOOTER0;
            scale = 1.15f; break;
        case ET_SPEAR:
            region = frame ? REG_GOBLIN_SPEAR1 : REG_GOBLIN_SPEAR0;
            scale = 1.15f; break;
        case ET_BOAR:
            region = frame ? REG_BOAR1 : REG_BOAR0;
            scale = 1.35f; break;
        case ET_TURRET:
            region = frame ? REG_TURRET1 : REG_TURRET0;
            scale = 1.15f; flip = false; break;
        case ET_SHAMAN:
            region = frame ? REG_SHAMAN1 : REG_SHAMAN0;
            scale = 1.15f; break;
        case ET_BOSS_SLIME:
            region = frame ? REG_SLIME1 : REG_SLIME0;
            scale = 2.25f; flip = false;
            bob = 0.0f;
            break;
        case ET_BOSS_KNIGHT:
            region = frame ? REG_COLOSSUS1 : REG_COLOSSUS0;
            scale = 2.25f; flip = false;
            bob = 0.0f;
            break;
        default: break;
    }
    const TexRegion &tr = g_regions[region];
    drawW = (float)tr.w * scale;
    drawH = (float)tr.h * scale;
    float alpha = 255.0f;
    uint32_t color = mkRGBA(255, 255, 255, (int)alpha);
    bool flashing = e.hitFlash > 0.0f;

    /* Soft shadow */
    if (e.type != ET_BOSS_SLIME && e.type != ET_BOSS_KNIGHT) {
        drawSprite(REG_SHADOW, x - 9.0f, y + drawH * 0.28f, 18.0f, 12.0f, false, mkRGBA(255, 255, 255, 160));
    } else {
        drawSprite(REG_SHADOW, x - 28.0f, y + 18.0f, 56.0f, 22.0f, false, mkRGBA(255, 255, 255, 190));
    }

    drawSprite(region, x - drawW * 0.5f, y - drawH * 0.55f + bob, drawW, drawH, flip, color);

    /* White hit flash overlay (approximated with translucent white silhouette). */
    if (flashing) {
        drawSprite(region, x - drawW * 0.5f, y - drawH * 0.55f + bob, drawW, drawH, flip,
                   mkRGBA(255, 255, 255, 150));
    }

    /* Weapon details drawn toward the player for spear goblin / shaman. */
    if (e.type == ET_SPEAR) {
        float ang = atan2f(g_player.y - e.y, g_player.x - e.x);
        float len = (e.phase == 1) ? 30.0f : 24.0f;
        float hx = x + cosf(ang) * 4.0f, hy = y + sinf(ang) * 4.0f + 2.0f;
        float tx = hx + cosf(ang) * len, ty = hy + sinf(ang) * len;
        drawBeamRect(hx, hy, tx, ty, 3.0f, hexColor(0x3A2414));
        drawBeamRect(hx, hy, tx, ty, 1.5f, hexColor(0xB07A42));
        drawBeamRect(tx - cosf(ang) * 6.0f, ty - sinf(ang) * 6.0f, tx + cosf(ang) * 3.0f,
                     ty + sinf(ang) * 3.0f, 4.5f, hexColor(0xE8F0FF));
    } else if (e.type == ET_SHAMAN) {
        float ang = atan2f(g_player.y - e.y, g_player.x - e.x);
        float hx = x + cosf(ang) * 6.0f, hy = y + sinf(ang) * 3.0f;
        float tx = hx + cosf(ang) * 16.0f, ty = hy + sinf(ang) * 16.0f - 4.0f;
        drawBeamRect(hx, hy, tx, ty, 3.0f, hexColor(0x3A2414));
        drawBeamRect(hx, hy, tx, ty, 1.5f, hexColor(0x8A5A2C));
        drawCircleRect(tx, ty, 4.5f, hexColor(0x08080C));
        drawCircleRect(tx, ty, 3.0f, hexColor(0xFF6A2A));
        drawCircleRect(tx - 1.0f, ty - 1.0f, 1.3f, hexColor(0xFFF0A0));
    }

    /* Charge / windup telegraphs */
    if ((e.type == ET_BOAR && e.phase == 1) || (e.isBoss && e.charging)) {
        float p = 1.0f - fmodf(g_worldTime * 8.0f, 1.0f);
        drawTextCentered(x, y - drawH * 0.62f - 10.0f, "!", 1.5f, mkRGBA(255, 90, 70, 180 + (int)(p * 75.0f)));
    }

    /* Small health bar for damaged regular enemies. */
    if (!e.isBoss && e.hp < e.maxHp) {
        float bw = 20.0f;
        float bx = x - bw * 0.5f;
        float by = y - drawH * 0.55f - 7.0f + bob;
        drawRect(bx - 1.0f, by - 1.0f, bw + 2.0f, 5.0f, mkRGBA(8, 8, 14, 200));
        float frac = clampf(e.hp / e.maxHp, 0.0f, 1.0f);
        drawRect(bx, by, bw * frac, 3.0f, mkRGBA(232, 72, 72, 255));
        drawRect(bx, by, bw * frac, 1.0f, mkRGBA(255, 150, 140, 200));
    }
}

/* ------------------------------------------------------------------ */
/* World rendering                                                     */
/* ------------------------------------------------------------------ */
static void renderWorld() {
    Player &p = g_player;
    if (g_shake > 0.0f) {
        float mag = g_shake * 10.0f;
        g_renderShakeX = rngRange(-mag, mag);
        g_renderShakeY = rngRange(-mag, mag);
    } else {
        g_renderShakeX = 0.0f;
        g_renderShakeY = 0.0f;
    }

    /* Tiles */
    int tx0 = (int)floorf(g_camX / (float)TILE_SIZE) - 1;
    int ty0 = (int)floorf(g_camY / (float)TILE_SIZE) - 1;
    int tx1 = tx0 + 480 / TILE_SIZE + 3;
    int ty1 = ty0 + 272 / TILE_SIZE + 3;
    if (tx0 < 0) tx0 = 0;
    if (ty0 < 0) ty0 = 0;
    if (tx1 > MAP_W - 1) tx1 = MAP_W - 1;
    if (ty1 > MAP_H - 1) ty1 = MAP_H - 1;

    for (int ty = ty0; ty <= ty1; ++ty) {
        for (int tx = tx0; tx <= tx1; ++tx) {
            uint8_t t = g_tiles[ty][tx];
            if (t == T_VOID) continue;
            float x = scrX((float)(tx * TILE_SIZE));
            float y = scrY((float)(ty * TILE_SIZE));
            RegionId reg = REG_FLOOR_A;
            bool shadowed = false;
            switch (t) {
                case T_FLOOR: {
                    uint32_t h = hash2(tx, ty, 0x51u) % 10u;
                    reg = (h < 5) ? REG_FLOOR_A : ((h < 8) ? REG_FLOOR_B : REG_FLOOR_A);
                    shadowed = true;
                    break;
                }
                case T_FLOOR_DARK:
                    reg = REG_FLOOR_DARK; shadowed = true; break;
                case T_FLOOR_MOSS:
                    reg = REG_FLOOR_MOSS; shadowed = true; break;
                case T_FLOOR_CRACK:
                    reg = REG_FLOOR_B; shadowed = true; break;
                case T_CORRIDOR:
                    reg = REG_CORRIDOR; shadowed = true; break;
                case T_WALL: {
                    uint8_t below = inMap(tx, ty + 1) ? g_tiles[ty + 1][tx] : T_VOID;
                    bool facesFloor = (below != T_VOID && below != T_WALL);
                    reg = facesFloor ? REG_WALL_FACE : REG_WALL_TOP;
                    break;
                }
                case T_GATE:
                    reg = isGateLockedTile(tx, ty) ? REG_GATE : REG_CORRIDOR;
                    shadowed = !isGateLockedTile(tx, ty);
                    break;
                case T_SPIKE:
                    reg = spikesExtended() ? REG_SPIKE_UP : REG_SPIKE_DOWN;
                    shadowed = true;
                    break;
                case T_PORTAL: {
                    int f = ((int)(g_worldTime * 8.0f)) & 1;
                    reg = f ? REG_PORTAL1 : REG_PORTAL0;
                    shadowed = true;
                    break;
                }
                default: break;
            }
            drawSprite(reg, x, y, 16.0f, 16.0f, false, 0xFFFFFFFFu);
            if (shadowed) {
                uint8_t above = inMap(tx, ty - 1) ? g_tiles[ty - 1][tx] : T_VOID;
                if (above == T_WALL) {
                    drawRect(x, y, 16.0f, 5.0f, mkRGBA(0, 0, 0, 95));
                    drawRect(x, y + 5.0f, 16.0f, 2.0f, mkRGBA(0, 0, 0, 45));
                }
            }
        }
    }

    /* Portal glow underlay */
    for (int ty = ty0; ty <= ty1; ++ty) {
        for (int tx = tx0; tx <= tx1; ++tx) {
            if (g_tiles[ty][tx] == T_PORTAL) {
                float gx = scrX((float)(tx * TILE_SIZE + 8));
                float gy = scrY((float)(ty * TILE_SIZE + 8));
                float pulse = 0.5f + 0.5f * sinf(g_worldTime * 5.0f);
                drawRingRect(gx, gy, 14.0f + pulse * 4.0f, 3.0f, mkRGBA(95, 208, 255, 90 + (int)(pulse * 80.0f)));
                drawTextCentered(gx, gy - 27.0f, "NEXT FLOOR", 0.75f, mkRGBA(160, 230, 255, 220));
            }
        }
    }

    /* Shadows for chests, breakables and pickups */
    for (int i = 0; i < MAX_CHESTS; ++i) {
        Chest &c = g_chests[i];
        if (!c.active) continue;
        drawSprite(REG_SHADOW, scrX(c.x) - 11.0f, scrY(c.y) + 4.0f, 22.0f, 12.0f, false, mkRGBA(255, 255, 255, 170));
    }
    for (int i = 0; i < MAX_BREAKABLES; ++i) {
        Breakable &b = g_breakables[i];
        if (!b.active) continue;
        drawSprite(REG_SHADOW, scrX(b.x) - 9.0f, scrY(b.y) + 3.0f, 18.0f, 10.0f, false, mkRGBA(255, 255, 255, 170));
    }
    for (int i = 0; i < MAX_PICKUPS; ++i) {
        Pickup &pk = g_pickups[i];
        if (!pk.active) continue;
        float bobOff = (pk.type == PK_WEAPON) ? 0.0f : sinf(g_worldTime * 3.0f + pk.bob) * 2.0f;
        drawSprite(REG_SHADOW, scrX(pk.x) - 7.0f, scrY(pk.y) + 6.0f + bobOff * 0.3f, 14.0f, 8.0f,
                   false, mkRGBA(255, 255, 255, 150));
    }

    /* Chests */
    for (int i = 0; i < MAX_CHESTS; ++i) {
        Chest &c = g_chests[i];
        if (!c.active) continue;
        float x = scrX(c.x), y = scrY(c.y);
        RegionId reg;
        if (c.golden) reg = c.open ? REG_GOLD_CHEST_OPEN : REG_GOLD_CHEST;
        else reg = c.open ? REG_CHEST_OPEN : REG_CHEST;
        if (!c.open && c.golden) {
            float pulse = 0.5f + 0.5f * sinf(g_worldTime * 4.0f);
            drawRingRect(x, y, 15.0f + pulse * 3.0f, 2.0f, mkRGBA(255, 226, 122, 70 + (int)(pulse * 70.0f)));
        }
        drawSprite(reg, x - 11.0f, y - 13.0f, 22.0f, 22.0f, false, 0xFFFFFFFFu);
        if (c.openTimer > 0.0f) {
            float a = clampf(c.openTimer / 0.4f, 0.0f, 1.0f);
            drawRingRect(x, y, 20.0f + (1.0f - a) * 26.0f, 2.5f, mkRGBA(255, 240, 170, (int)(a * 200.0f)));
        }
        if (!c.open) {
            bool near = (fabsf(c.x - p.x) < 30.0f && fabsf(c.y - p.y) < 30.0f);
            if (near) {
                float bl = 0.6f + 0.4f * sinf(g_worldTime * 8.0f);
                drawTextCentered(x, y - 26.0f, "[SQUARE] OPEN", 0.75f, mkRGBA(255, 240, 170, (int)(140 + bl * 115)));
            }
        }
    }

    /* Breakables */
    for (int i = 0; i < MAX_BREAKABLES; ++i) {
        Breakable &b = g_breakables[i];
        if (!b.active) continue;
        float x = scrX(b.x), y = scrY(b.y);
        RegionId reg = (b.kind == BK_BARREL) ? REG_BARREL : REG_CRATE;
        float jitter = 0.0f;
        if (b.exploding) jitter = rngRange(-1.5f, 1.5f);
        uint32_t col = (b.hitFlash > 0.0f) ? mkRGBA(255, 200, 190, 255) : 0xFFFFFFFFu;
        drawSprite(reg, x - 9.0f + jitter, y - 10.0f, 18.0f, 18.0f, false, col);
        if (b.exploding) {
            float pulse = 0.5f + 0.5f * sinf(g_worldTime * 40.0f);
            drawCircleRect(x, y - 1.0f, 12.0f + pulse * 3.0f, mkRGBA(255, 80, 40, 70 + (int)(pulse * 60.0f)));
        }
    }

    /* Pickups */
    for (int i = 0; i < MAX_PICKUPS; ++i) {
        Pickup &pk = g_pickups[i];
        if (!pk.active) continue;
        float x = scrX(pk.x);
        float bobOff = sinf(g_worldTime * 3.0f + pk.bob) * 2.0f;
        float y = scrY(pk.y) + bobOff;
        if (pk.type == PK_COIN) {
            drawSprite(REG_COIN, x - 7.0f, y - 7.0f, 14.0f, 14.0f, false, 0xFFFFFFFFu);
        } else if (pk.type == PK_MANA) {
            float pulse = 0.5f + 0.5f * sinf(g_worldTime * 5.0f + pk.bob);
            drawRingRect(x, y, 9.0f + pulse * 2.0f, 1.5f, mkRGBA(110, 190, 255, 90));
            drawSprite(REG_MANA, x - 8.0f, y - 8.0f, 16.0f, 16.0f, false, 0xFFFFFFFFu);
        } else if (pk.type == PK_HEART) {
            drawSprite(REG_HEART, x - 8.0f, y - 8.0f, 16.0f, 16.0f, false, 0xFFFFFFFFu);
        } else if (pk.type == PK_POTION) {
            drawSprite(REG_POTION, x - 8.0f, y - 8.0f, 16.0f, 16.0f, false, 0xFFFFFFFFu);
        } else if (pk.type == PK_WEAPON) {
            if (pk.weaponId >= 0 && pk.weaponId < WEAPON_COUNT) {
                float pulse = 0.5f + 0.5f * sinf(g_worldTime * 4.0f);
                drawRingRect(x, y, 13.0f + pulse * 2.5f, 2.0f, mkRGBA(255, 226, 122, 90 + (int)(pulse * 70.0f)));
                float rot = sinf(g_worldTime * 2.0f + pk.bob) * 0.18f;
                drawSpriteRotScaled(kWeaponTex[pk.weaponId], x, y, rot, 1.5f, 8.0f, 8.0f, 0xFFFFFFFFu);
                bool near = (fabsf(pk.x - p.x) < 28.0f && fabsf(pk.y - p.y) < 28.0f);
                if (near) {
                    float bl = 0.6f + 0.4f * sinf(g_worldTime * 8.0f);
                    drawTextCentered(x, y - 26.0f, "[SQUARE] SWAP", 0.75f, mkRGBA(255, 240, 170, (int)(140 + bl * 115)));
                }
            }
        }
    }

    /* Enemies */
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Enemy &e = g_enemies[i];
        if (!e.active) continue;
        drawEnemySprite(e);
    }

    /* Bullets */
    for (int i = 0; i < MAX_BULLETS; ++i) {
        Bullet &b = g_bullets[i];
        if (!b.active) continue;
        float x = scrX(b.x), y = scrY(b.y);
        RegionId reg = REG_BULLET_PLAYER;
        float sz = 11.0f;
        uint32_t col = 0xFFFFFFFFu;
        if (b.visual == 1) {
            reg = REG_BULLET_ENEMY; sz = 12.0f;
        } else if (b.visual == 2) {
            reg = REG_BULLET_FLAME;
            sz = 17.0f + sinf(g_worldTime * 20.0f + (float)i) * 1.5f;
        } else if (b.visual == 3) {
            reg = REG_BULLET_BOSS;
            sz = 13.0f + sinf(g_worldTime * 14.0f + (float)i) * 1.0f;
            drawRingRect(x, y, 8.0f + sinf(g_worldTime * 10.0f + (float)i) * 1.5f, 1.5f,
                         mkRGBA(190, 90, 255, 110));
        }
        if (b.fromPlayer && b.crit) col = mkRGBA(255, 240, 180, 255);
        if (b.visual != 3) {
            float sp = sqrtf(b.vx * b.vx + b.vy * b.vy);
            if (sp > 1.0f) {
                uint32_t sc = (b.visual == 2) ? mkRGBA(255, 120, 40, 110)
                            : (b.fromPlayer ? mkRGBA(255, 232, 120, 100)
                                            : mkRGBA(255, 90, 80, 100));
                drawBeamRect(x, y, x - b.vx / sp * 10.0f, y - b.vy / sp * 10.0f,
                             sz * 0.35f, sc);
            }
        }
        drawSprite(reg, x - sz * 0.5f, y - sz * 0.5f, sz, sz, false, col);
    }

    /* Player */
    {
        float x = scrX(p.x), y = scrY(p.y);
        bool dodge = (p.dodgeTimer > 0.0f);
        float bob = 0.0f;
        RegionId reg;
        if (p.character == 0) {
            if (p.moving) {
                int fr = ((int)(p.animTime)) % 2;
                reg = fr ? REG_KNIGHT1 : REG_KNIGHT2;
            } else reg = REG_KNIGHT0;
        } else {
            if (p.moving) {
                int fr = ((int)(p.animTime)) % 2;
                reg = fr ? REG_ROGUE1 : REG_ROGUE2;
            } else reg = REG_ROGUE0;
        }
        if (!p.moving && !dodge) bob = sinf(g_worldTime * 3.0f) * 0.8f;
        bool flip = (p.facing < 0);

        /* Shadow */
        drawSprite(REG_SHADOW, x - 9.0f, y + 3.0f, 18.0f, 10.0f, false, mkRGBA(255, 255, 255, 185));

        /* Dual wield golden aura */
        if (p.dualTimer > 0.0f) {
            float pulse = 0.5f + 0.5f * sinf(g_worldTime * 12.0f);
            drawRingRect(x, y + 4.0f, 13.0f + pulse * 2.5f, 2.0f, mkRGBA(255, 224, 112, 130 + (int)(pulse * 90.0f)));
        }
        /* Rogue crit-ready sparkle */
        if (p.critNext) {
            drawRingRect(x, y + 4.0f, 12.0f + sinf(g_worldTime * 9.0f) * 1.5f, 1.5f, mkRGBA(255, 120, 140, 170));
        }

        int alpha = 255;
        if (p.invuln > 0.0f && !dodge && ((int)(p.invuln * 22.0f) & 1)) alpha = 120;

        if (dodge) {
            /* Roll visual: spin the sprite. */
            float ang = p.dodgeAngle + (1.0f - p.dodgeTimer / 0.30f) * 6.2831853f;
            drawSpriteRotScaled(reg, x, y, ang, 1.0f, 8.0f, 8.0f, mkRGBA(255, 255, 255, 220), flip);
        } else {
            if (p.hitFlash > 0.0f) {
                drawSprite(reg, x - 8.0f, y - 10.0f + bob, 16.0f, 16.0f, flip, mkRGBA(255, 170, 160, alpha));
            } else {
                drawSprite(reg, x - 8.0f, y - 10.0f + bob, 16.0f, 16.0f, flip, mkRGBA(255, 255, 255, alpha));
            }
        }

        /* Weapon(s) rotated toward aim angle */
        int wid = p.weapons[p.curWeapon];
        if (wid >= 0 && wid < WEAPON_COUNT) {
            float ang = p.aimAngle;
            float ca = cosf(ang), sa = sinf(ang);
            float perp1 = 7.0f;
            float hx = x + ca * 2.0f - sa * perp1;
            float hy = y + sa * 2.0f + ca * perp1 - 2.0f;
            uint32_t wcol = (p.critNext) ? mkRGBA(255, 230, 170, 255) : 0xFFFFFFFFu;
            drawSpriteRotScaled(kWeaponTex[wid], hx, hy, ang, 1.35f, 4.0f, 9.0f, wcol);
            if (p.dualTimer > 0.0f) {
                float hx2 = x + ca * 2.0f + sa * perp1;
                float hy2 = y + sa * 2.0f - ca * perp1 - 2.0f;
                drawSpriteRotScaled(kWeaponTex[wid], hx2, hy2, ang, 1.35f, 4.0f, 9.0f, wcol);
            }
        }
    }

    /* Beams (laser) */
    for (int i = 0; i < MAX_BEAMS; ++i) {
        Beam &b = g_beams[i];
        if (!b.active) continue;
        float a = clampf(b.life / b.maxLife, 0.0f, 1.0f);
        float x0 = scrX(b.x0), y0 = scrY(b.y0);
        float x1 = scrX(b.x1), y1 = scrY(b.y1);
        uint32_t outer = mkRGBA(63, 184, 255, (int)(a * 150.0f));
        uint32_t inner = mkRGBA(230, 250, 255, (int)(a * 255.0f));
        drawBeamRect(x0, y0, x1, y1, b.width * 1.8f, outer);
        drawBeamRect(x0, y0, x1, y1, b.width * 0.5f, inner);
    }

    /* Slash arcs */
    for (int i = 0; i < MAX_SLASHES; ++i) {
        Slash &s = g_slashes[i];
        if (!s.active) continue;
        float a = clampf(s.life / s.maxLife, 0.0f, 1.0f);
        float prog = 1.0f - a;
        float cx = scrX(s.x), cy = scrY(s.y);
        float sweepStart = s.angle - s.halfArc;
        float sweepEnd = sweepStart + s.halfArc * 2.0f * clampf(prog * 1.6f + 0.35f, 0.0f, 1.0f);
        float fadeStart = s.angle - s.halfArc + (sweepEnd - sweepStart) * clampf(prog * 1.3f, 0.0f, 0.7f);
        uint32_t col = s.color;
        int cr = (int)((col >> 0) & 0xFF) & 0xFF;
        /* our colors are packed AABBGGRR */
        uint32_t outerCol = (col & 0x00FFFFFFu) | ((uint32_t)(int)(a * 190.0f) << 24);
        uint32_t innerCol = 0x00FFFFFFu | ((uint32_t)(int)(a * 235.0f) << 24);
        drawWedgeArc(cx, cy, fadeStart, sweepEnd, s.radius * 0.55f, s.radius, outerCol);
        drawWedgeArc(cx, cy, fadeStart + 0.12f, sweepEnd, s.radius * 0.78f, s.radius * 0.98f, innerCol);
        (void)cr;
    }

    /* Particles */
    for (int i = 0; i < MAX_PARTICLES; ++i) {
        Particle &pt = g_particles[i];
        if (!pt.active) continue;
        float a = clampf(pt.life / pt.maxLife, 0.0f, 1.0f);
        float x = scrX(pt.x), y = scrY(pt.y);
        switch (pt.kind) {
            case PK_PIXEL:
            case PK_SHELL: {
                uint32_t c = (pt.color & 0x00FFFFFFu) | ((uint32_t)(int)(a * 255.0f) << 24);
                float sz = pt.size;
                if (pt.kind == PK_SHELL) {
                    drawRect(x - sz * 0.5f, y - sz * 0.3f, sz * 1.4f, sz * 0.7f, c);
                } else {
                    drawRect(x - sz * 0.5f, y - sz * 0.5f, sz, sz, c);
                }
                break;
            }
            case PK_SMOKE: {
                uint32_t c = (pt.color & 0x00FFFFFFu) | ((uint32_t)(int)(a * 140.0f) << 24);
                drawSprite(REG_PUFF, x - pt.size * 0.5f, y - pt.size * 0.5f, pt.size, pt.size, false, c);
                break;
            }
            case PK_MUZZLE: {
                uint32_t c = (pt.color & 0x00FFFFFFu) | ((uint32_t)(int)(a * 255.0f) << 24);
                drawSprite(REG_MUZZLE, x - pt.size * 0.5f, y - pt.size * 0.5f, pt.size, pt.size, false, c);
                break;
            }
            case PK_TELEPORT: {
                float grow = 1.0f - a;
                float sz = pt.size * (0.5f + grow * 0.8f);
                uint32_t c = (pt.color & 0x00FFFFFFu) | ((uint32_t)(int)(a * 255.0f) << 24);
                drawSprite(REG_TELEPORT, x - sz * 0.5f, y - sz * 0.5f, sz, sz, false, c);
                break;
            }
            case PK_SPARK: {
                uint32_t c = (pt.color & 0x00FFFFFFu) | ((uint32_t)(int)(a * 255.0f) << 24);
                drawSprite(REG_SPARK, x - pt.size * 0.5f, y - pt.size * 0.5f, pt.size, pt.size, false, c);
                break;
            }
            case PK_RING: {
                float radius = pt.size * (0.25f + (1.0f - a) * 0.85f);
                uint32_t c = (pt.color & 0x00FFFFFFu) | ((uint32_t)(int)(a * 220.0f) << 24);
                drawRingRect(x, y, radius, 3.0f, c);
                break;
            }
            case PK_FLASH: {
                float sz = pt.size * (0.6f + (1.0f - a) * 0.6f);
                drawCircleRect(x, y, sz * 0.5f, mkRGBA(255, 230, 160, (int)(a * 200.0f)));
                drawCircleRect(x, y, sz * 0.28f, mkRGBA(255, 255, 255, (int)(a * 240.0f)));
                break;
            }
            case PK_FIRE: {
                uint32_t c = (pt.color & 0x00FFFFFFu) | ((uint32_t)(int)(a * 235.0f) << 24);
                drawSprite(REG_BULLET_FLAME, x - pt.size * 0.5f, y - pt.size * 0.5f, pt.size, pt.size, false, c);
                break;
            }
            default: break;
        }
    }

    /* Enemies health bars for bosses are drawn in HUD; active boss aura ring: */
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Enemy &e = g_enemies[i];
        if (e.active && e.isBoss) {
            float gx = scrX(e.x), gy = scrY(e.y);
            float pulse = 0.5f + 0.5f * sinf(g_worldTime * 4.0f);
            drawRingRect(gx, gy + 18.0f, 28.0f + pulse * 4.0f, 2.0f, mkRGBA(180, 70, 255, 80 + (int)(pulse * 70.0f)));
        }
    }
}
