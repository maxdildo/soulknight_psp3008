/*
 * render_hud.inc - translucent HUD panels, minimap, boss HP bar,
 * title / character select and game-over screens.
 */

static int g_mode = 0;          /* 0 = title, 1 = playing */
static int g_menuSel = 0;       /* 0 = knight, 1 = rogue */
static float g_menuTime = 0.0f;
static uint32_t g_menuPrevButtons = 0;

/* ------------------------------------------------------------------ */
/* HUD primitives                                                      */
/* ------------------------------------------------------------------ */
static void hudPanel(float x, float y, float w, float h) {
    drawRect(x, y, w, h, mkRGBA(8, 10, 20, 155));
    drawRectOutline(x, y, w, h, 1.0f, mkRGBA(130, 160, 220, 115));
    drawRect(x + 1.0f, y + 1.0f, w - 2.0f, 1.0f, mkRGBA(255, 255, 255, 26));
}

static void hudBar(float x, float y, float w, float h, float frac,
                   uint32_t fill, uint32_t hi, uint32_t back) {
    drawRect(x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, mkRGBA(4, 5, 10, 225));
    drawRect(x, y, w, h, back);
    frac = clampf(frac, 0.0f, 1.0f);
    if (frac > 0.001f) {
        float fw = w * frac;
        drawRect(x, y, fw, h, fill);
        drawRect(x, y, fw, 1.5f, hi);
        drawRect(x, y + h - 1.0f, fw, 1.0f, mkRGBA(0, 0, 0, 70));
        /* small segment ticks */
        for (float sx = x + 11.0f; sx < x + fw - 1.0f; sx += 11.0f) {
            drawRect(sx, y, 1.0f, h, mkRGBA(0, 0, 0, 55));
        }
    }
}

static void renderStatusPanel() {
    Player &p = g_player;
    float x = 8.0f, y = 8.0f, w = 134.0f, h = 74.0f;
    hudPanel(x, y, w, h);
    char buf[32];

    /* HP row */
    drawSprite(REG_HEART, x + 5.0f, y + 3.0f, 12.0f, 12.0f, false, 0xFFFFFFFFu);
    float hpFrac = p.hp / (p.maxHp > 0.0f ? p.maxHp : 1.0f);
    hudBar(x + 21.0f, y + 6.0f, 66.0f, 7.0f, hpFrac,
           mkRGBA(226, 52, 66, 255), mkRGBA(255, 150, 140, 210), mkRGBA(52, 18, 26, 240));
    snprintf(buf, sizeof(buf), "%d/%d", (int)(p.hp + 0.5f), (int)(p.maxHp + 0.5f));
    drawText(x + 94.0f, y + 5.0f, buf, 1.0f, mkRGBA(255, 225, 225, 255));

    /* Armor row (grey shield icon) */
    {
        float ix = x + 8.0f, iy = y + 22.0f;
        drawRect(ix - 1.0f, iy - 1.0f, 10.0f, 11.0f, mkRGBA(6, 8, 14, 230));
        drawRect(ix, iy, 8.0f, 8.0f, mkRGBA(150, 160, 180, 255));
        drawRect(ix + 1.0f, iy + 1.0f, 6.0f, 5.0f, mkRGBA(104, 114, 136, 255));
        drawRect(ix + 3.0f, iy + 8.0f, 2.0f, 2.0f, mkRGBA(150, 160, 180, 255));
        drawRect(ix + 1.0f, iy + 1.0f, 2.0f, 1.0f, mkRGBA(220, 228, 245, 230));
    }
    float armorFrac = p.armor / (p.maxArmor > 0.0f ? p.maxArmor : 1.0f);
    hudBar(x + 21.0f, y + 23.0f, 66.0f, 7.0f, armorFrac,
           mkRGBA(156, 168, 190, 255), mkRGBA(225, 234, 250, 210), mkRGBA(28, 32, 44, 240));
    snprintf(buf, sizeof(buf), "%d/%d", (int)(p.armor + 0.5f), (int)(p.maxArmor + 0.5f));
    drawText(x + 94.0f, y + 22.0f, buf, 1.0f, mkRGBA(220, 228, 242, 255));

    /* Mana / energy row */
    drawSprite(REG_MANA, x + 5.0f, y + 35.0f, 12.0f, 12.0f, false, 0xFFFFFFFFu);
    float manaFrac = p.energy / (p.maxEnergy > 0.0f ? p.maxEnergy : 1.0f);
    hudBar(x + 21.0f, y + 40.0f, 66.0f, 7.0f, manaFrac,
           mkRGBA(64, 140, 246, 255), mkRGBA(170, 225, 255, 220), mkRGBA(14, 26, 52, 240));
    snprintf(buf, sizeof(buf), "%d", (int)(p.energy + 0.5f));
    drawText(x + 94.0f, y + 39.0f, buf, 1.0f, mkRGBA(200, 232, 255, 255));

    /* Skill row */
    const char *label;
    float frac;
    uint32_t skCol;
    if (p.character == 0 && p.dualTimer > 0.0f) {
        label = "DUAL WIELD ACTIVE";
        frac = p.dualTimer / 5.0f;
        skCol = mkRGBA(255, 236, 160, 255);
    } else if (p.skillCooldown <= 0.0f) {
        if (p.character == 0) label = "CIRCLE: DUAL WIELD";
        else label = p.critNext ? "CRIT READY!" : "CIRCLE: DODGE ROLL";
        frac = 1.0f;
        skCol = p.critNext ? mkRGBA(255, 170, 185, 255) : mkRGBA(255, 226, 130, 255);
    } else {
        label = (p.character == 0) ? "DUAL RECHARGE" : "DODGE RECHARGE";
        frac = 1.0f - p.skillCooldown / (p.skillMaxCooldown > 0.0f ? p.skillMaxCooldown : 1.0f);
        skCol = mkRGBA(160, 176, 205, 235);
    }
    drawText(x + 5.0f, y + 53.0f, label, 0.82f, skCol);
    uint32_t skFill = (p.skillCooldown <= 0.0f || p.dualTimer > 0.0f) ? mkRGBA(255, 210, 90, 255)
                                                                     : mkRGBA(110, 130, 170, 255);
    hudBar(x + 5.0f, y + 63.0f, 124.0f, 4.0f, frac, skFill,
           mkRGBA(255, 245, 200, 200), mkRGBA(20, 22, 34, 235));
}

static void renderMinimap() {
    float px = 372.0f, py = 8.0f, pw = 100.0f, ph = 102.0f;
    hudPanel(px, py, pw, ph);
    const float cell = 12.0f, step = 15.0f;
    float mx = px + (pw - (4.0f * step + cell)) * 0.5f;
    float my = py + 8.0f;

    /* Corridors first */
    for (int gy = 0; gy < ROOM_GRID; ++gy) {
        for (int gx = 0; gx < ROOM_GRID; ++gx) {
            int idxA = roomIndex(gx, gy);
            if (g_mapH[gy][gx] && gx + 1 < ROOM_GRID) {
                Room &a = g_rooms[idxA];
                Room &b = g_rooms[roomIndex(gx + 1, gy)];
                if (a.exists && b.exists) {
                    bool vis = (a.visited || b.visited);
                    uint32_t c = (a.visited && b.visited) ? mkRGBA(135, 165, 220, 200)
                               : (vis ? mkRGBA(100, 125, 175, 145) : mkRGBA(55, 70, 110, 90));
                    drawRect(mx + gx * step + cell, my + gy * step + 5.0f, step - cell, 2.0f, c);
                }
            }
            if (g_mapV[gy][gx] && gy + 1 < ROOM_GRID) {
                Room &a = g_rooms[idxA];
                Room &b = g_rooms[roomIndex(gx, gy + 1)];
                if (a.exists && b.exists) {
                    bool vis = (a.visited || b.visited);
                    uint32_t c = (a.visited && b.visited) ? mkRGBA(135, 165, 220, 200)
                               : (vis ? mkRGBA(100, 125, 175, 145) : mkRGBA(55, 70, 110, 90));
                    drawRect(mx + gx * step + 5.0f, my + gy * step + cell, 2.0f, step - cell, c);
                }
            }
        }
    }

    float pulse = 0.5f + 0.5f * sinf(g_worldTime * 6.0f);
    /* Rooms */
    for (int i = 0; i < ROOM_GRID * ROOM_GRID; ++i) {
        Room &r = g_rooms[i];
        if (!r.exists) continue;
        float cx = mx + r.gx * step;
        float cy = my + r.gy * step;
        uint32_t fill;
        if (!r.visited) fill = mkRGBA(34, 44, 74, 120);
        else if (r.state == RS_ACTIVE) fill = mkRGBA(196, 58, 70, 215 + (int)(pulse * 30.0f));
        else if (r.type == RT_START) fill = mkRGBA(64, 136, 136, 220);
        else fill = mkRGBA(82, 106, 158, 225);
        drawRect(cx, cy, cell, cell, mkRGBA(8, 10, 18, 210));
        drawRect(cx + 1.0f, cy + 1.0f, cell - 2.0f, cell - 2.0f, fill);
        if (r.type == RT_BOSS) {
            drawSprite(REG_SLIME0, cx + 0.5f, cy + 0.5f, 11.0f, 11.0f, false,
                       mkRGBA(255, 255, 255, r.visited ? 255 : 150));
        } else if (r.type == RT_GOLD) {
            drawSprite(REG_GOLD_CHEST, cx, cy, cell, cell, false,
                       mkRGBA(255, 255, 255, r.visited ? 255 : 140));
        }
        if (i == g_curRoom) {
            drawRectOutline(cx - 1.5f, cy - 1.5f, cell + 3.0f, cell + 3.0f, 1.5f,
                            mkRGBA(255, 236, 140, 190 + (int)(pulse * 65.0f)));
        }
    }

    /* Coin counter */
    drawSprite(REG_COIN, px + 14.0f, py + 86.0f, 12.0f, 12.0f, false, 0xFFFFFFFFu);
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", g_coins);
    drawText(px + 30.0f, py + 88.0f, buf, 1.2f, mkRGBA(255, 232, 160, 255));
    snprintf(buf, sizeof(buf), "1-%d", g_floor);
    drawText(px + pw - 12.0f - textWidth(buf, 1.0f), py + 89.5f, buf, 1.0f, mkRGBA(160, 205, 255, 235));
}

static void renderWeaponPanel() {
    Player &p = g_player;
    int wid = p.weapons[p.curWeapon];
    float x = 338.0f, y = 220.0f, w = 134.0f, h = 44.0f;
    hudPanel(x, y, w, h);
    if (wid >= 0 && wid < WEAPON_COUNT) {
        const WeaponDef &def = kWeapons[wid];
        bool ready = p.energy >= (float)def.cost;
        uint32_t tint = p.critNext ? mkRGBA(255, 226, 160, 255) : 0xFFFFFFFFu;
        drawSprite(kWeaponTex[wid], x + 8.0f, y + 8.0f, 28.0f, 28.0f, false, tint);
        drawText(x + 42.0f, y + 7.0f, def.name, 1.0f, mkRGBA(255, 240, 200, 255));
        char buf[32];
        if (def.cost == 0) snprintf(buf, sizeof(buf), "MANA: FREE");
        else snprintf(buf, sizeof(buf), "MANA: %d", def.cost);
        drawText(x + 42.0f, y + 18.0f, buf, 0.85f,
                 ready ? mkRGBA(150, 208, 255, 255) : mkRGBA(255, 120, 120, 255));
        if (p.weapons[1 - p.curWeapon] >= 0) {
            drawText(x + 42.0f, y + 29.0f, "[TRI] SWAP", 0.75f, mkRGBA(170, 185, 210, 230));
        } else {
            drawText(x + 42.0f, y + 29.0f, "[SQ] LOOT", 0.75f, mkRGBA(140, 155, 180, 190));
        }
    } else {
        drawText(x + 12.0f, y + 14.0f, "FISTS", 1.1f, mkRGBA(220, 224, 235, 255));
        drawText(x + 12.0f, y + 28.0f, "[SQ] PUNCH", 0.75f, mkRGBA(160, 175, 200, 220));
    }
}

static void renderBossBar() {
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        Enemy &e = g_enemies[i];
        if (!e.active || !e.isBoss) continue;
        const char *name = (e.type == ET_BOSS_SLIME) ? "GREAT SLIME" : "KNIGHT COLOSSUS";
        float bx = 148.0f, by = 248.0f, bw = 184.0f, bh = 10.0f;
        float frac = clampf(e.hp / e.maxHp, 0.0f, 1.0f);
        drawTextCentered(240.0f, by - 12.0f, name, 0.9f, mkRGBA(255, 228, 155, 255));
        drawRect(bx - 2.0f, by - 2.0f, bw + 4.0f, bh + 4.0f, mkRGBA(6, 6, 12, 225));
        drawRect(bx, by, bw, bh, mkRGBA(34, 14, 20, 240));
        drawRect(bx, by, bw * frac, bh, mkRGBA(214, 50, 62, 255));
        drawRect(bx, by, bw * frac, 2.0f, mkRGBA(255, 140, 120, 220));
        drawRect(bx, by + bh - 2.0f, bw * frac, 2.0f, mkRGBA(120, 20, 30, 180));
        for (float sx = bx + 23.0f; sx < bx + bw - 2.0f; sx += 23.0f) {
            drawRect(sx, by, 1.0f, bh, mkRGBA(0, 0, 0, 80));
        }
        drawRectOutline(bx - 2.0f, by - 2.0f, bw + 4.0f, bh + 4.0f, 1.5f, mkRGBA(240, 200, 110, 215));
        break;
    }
}

static void renderHUD() {
    renderStatusPanel();
    renderMinimap();
    renderWeaponPanel();
    renderBossBar();

    /* Floor label bottom-left */
    hudPanel(8.0f, 244.0f, 94.0f, 22.0f);
    char buf[32];
    snprintf(buf, sizeof(buf), "FLOOR 1-%d", g_floor);
    drawText(16.0f, 250.5f, buf, 1.05f, mkRGBA(175, 210, 255, 240));
}

/* ------------------------------------------------------------------ */
/* Game over overlay                                                   */
/* ------------------------------------------------------------------ */
static void renderGameOver() {
    drawRect(0.0f, 0.0f, 480.0f, 272.0f, mkRGBA(6, 4, 12, 185));
    float pulse = 0.5f + 0.5f * sinf(g_menuTime * 4.0f);
    drawTextCentered(242.0f, 84.0f, "YOU DIED", 3.2f, mkRGBA(4, 4, 10, 220));
    drawTextCentered(240.0f, 82.0f, "YOU DIED", 3.2f, mkRGBA(255, 86, 92, 255));
    char buf[64];
    snprintf(buf, sizeof(buf), "FLOOR 1-%d   COINS %d   KILLS %d", g_floor, g_coins, g_kills);
    drawTextCentered(240.0f, 122.0f, buf, 1.15f, mkRGBA(210, 222, 245, 245));
    drawTextCentered(240.0f, 152.0f, "PRESS X TO RETRY", 1.35f,
                     mkRGBA(255, 232, 140, 170 + (int)(pulse * 85.0f)));
    drawTextCentered(240.0f, 176.0f, "PRESS SELECT FOR TITLE", 0.95f, mkRGBA(160, 185, 220, 225));
}

/* ------------------------------------------------------------------ */
/* Title / character select                                            */
/* ------------------------------------------------------------------ */
static void renderTitle(int sel, float time) {
    /* Tiled dungeon backdrop, darkened */
    for (int gy = 0; gy < 272; gy += 16) {
        for (int gx = 0; gx < 480; gx += 16) {
            bool checker = (((gx / 16) + (gy / 16)) & 1) != 0;
            RegionId tile = checker ? REG_FLOOR_DARK : REG_CORRIDOR;
            uint32_t tint = checker ? mkRGBA(146, 158, 210, 255) : mkRGBA(118, 128, 178, 255);
            drawSprite(tile, (float)gx, (float)gy, 16.0f, 16.0f, false, tint);
        }
    }
    /* Darkening / vignette overlays */
    drawRect(0.0f, 0.0f, 480.0f, 272.0f, mkRGBA(9, 11, 26, 150));
    drawRect(0.0f, 0.0f, 480.0f, 16.0f, mkRGBA(4, 6, 14, 150));
    drawRect(0.0f, 256.0f, 480.0f, 16.0f, mkRGBA(4, 6, 14, 150));
    drawRect(0.0f, 0.0f, 20.0f, 272.0f, mkRGBA(4, 6, 14, 90));
    drawRect(460.0f, 0.0f, 20.0f, 272.0f, mkRGBA(4, 6, 14, 90));

    float tpulse = 0.5f + 0.5f * sinf(time * 2.4f);
    drawRingRect(240.0f, 40.0f, 118.0f + tpulse * 10.0f, 2.0f, mkRGBA(255, 222, 110, 24 + (int)(tpulse * 30.0f)));
    drawRingRect(240.0f, 40.0f, 150.0f + tpulse * 6.0f, 1.5f, mkRGBA(110, 170, 255, 20 + (int)(tpulse * 24.0f)));

    /* Title logo */
    drawTextCentered(242.0f, 21.0f, "SOUL KNIGHT", 4.0f, mkRGBA(4, 5, 12, 220));
    drawTextCentered(240.0f, 19.0f, "SOUL KNIGHT", 4.0f, mkRGBA(255, 226, 112, 255));
    drawTextCentered(240.0f, 19.0f - 1.0f, "SOUL KNIGHT", 4.0f, mkRGBA(255, 244, 190, 70));
    drawTextCentered(240.0f, 54.0f, "PSP-3008 EDITION", 1.15f, mkRGBA(150, 210, 255, 255));

    /* Character cards */
    for (int c = 0; c < 2; ++c) {
        float cx0 = (c == 0) ? 84.0f : 254.0f;
        float cy0 = 74.0f;
        float cw = 142.0f, ch = 120.0f;
        float ccx = cx0 + cw * 0.5f;
        bool selected = (c == sel);
        float pulse = 0.5f + 0.5f * sinf(time * 5.0f);

        drawRect(cx0, cy0, cw, ch, mkRGBA(10, 12, 24, selected ? 195 : 150));
        if (selected) {
            drawRect(cx0, cy0, cw, ch, mkRGBA(255, 224, 112, 16 + (int)(pulse * 24.0f)));
            drawRectOutline(cx0, cy0, cw, ch, 2.5f, mkRGBA(255, 226, 120, 255));
            drawRectOutline(cx0 - 3.5f, cy0 - 3.5f, cw + 7.0f, ch + 7.0f, 1.0f,
                            mkRGBA(255, 226, 120, 50 + (int)(pulse * 90.0f)));
        } else {
            drawRectOutline(cx0, cy0, cw, ch, 1.5f, mkRGBA(100, 122, 172, 165));
        }

        float sb = selected ? sinf(time * 4.0f) * 2.5f : 0.0f;
        if (selected) {
            drawRingRect(ccx, cy0 + 38.0f, 34.0f + pulse * 3.0f, 2.0f, mkRGBA(255, 226, 120, 120));
        }
        RegionId reg = (c == 0) ? REG_KNIGHT0 : REG_ROGUE0;
        uint32_t tint = selected ? 0xFFFFFFFFu : mkRGBA(146, 158, 190, 255);
        drawSprite(REG_SHADOW, ccx - 22.0f, cy0 + 60.0f, 44.0f, 12.0f, false, mkRGBA(255, 255, 255, 160));
        drawSprite(reg, ccx - 32.0f, cy0 + 3.0f + sb, 64.0f, 64.0f, false, tint);

        drawTextCentered(ccx, cy0 + 76.0f, c == 0 ? "KNIGHT" : "ROGUE", 1.5f,
                         selected ? mkRGBA(255, 226, 120, 255) : mkRGBA(188, 200, 222, 255));
        drawTextCentered(ccx, cy0 + 91.0f, c == 0 ? "DUAL WIELD" : "DODGE ROLL", 0.95f,
                         selected ? mkRGBA(255, 255, 255, 255) : mkRGBA(165, 178, 205, 255));
        drawTextCentered(ccx, cy0 + 103.0f, c == 0 ? "5S DOUBLE FIRE" : "ROLL + CRIT HIT", 0.75f,
                         mkRGBA(150, 185, 230, 235));
    }

    /* Controls */
    drawTextCentered(240.0f, 200.0f, "X: SHOOT   SQUARE: INTERACT / SWAP / PUNCH   TRIANGLE: SWAP", 0.78f,
                     mkRGBA(190, 205, 230, 235));
    drawTextCentered(240.0f, 211.0f, "CIRCLE: SKILL   STICK / DPAD: MOVE   AUTO-AIM NEAREST FOE", 0.78f,
                     mkRGBA(190, 205, 230, 235));

    float blink = 0.5f + 0.5f * sinf(time * 4.5f);
    drawTextCentered(240.0f, 228.0f, "PRESS X TO START", 1.45f,
                     mkRGBA(255, 235, 150, 170 + (int)(blink * 85.0f)));
    drawTextCentered(240.0f, 250.0f, "LEFT / RIGHT: CHOOSE HERO", 0.85f, mkRGBA(150, 175, 210, 225));
}
