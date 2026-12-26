/*
 * gfx_art.inc - procedural pixel-art atlas (tiles, pickups, weapons, font)
 */

static uint32_t shadeHex(uint32_t rgb, int delta, int alpha = 255) {
    int r = (int)((rgb >> 16) & 0xFF) + delta;
    int g = (int)((rgb >> 8) & 0xFF) + delta;
    int b = (int)(rgb & 0xFF) + delta;
    return mkRGBA(r, g, b, alpha);
}

/* ------------------------------------------------------------------ */
/* ASCII sprite palette                                                */
/* ------------------------------------------------------------------ */
static uint32_t palPx(char c) {
    switch (c) {
        case '.': return 0u;
        case 'K': return hexColor(0x08080C);
        case 'k': return hexColor(0x1C1C26);
        case 'X': return hexColor(0x101420);
        case 'W': return hexColor(0xFFFFFF);
        case 'S': return hexColor(0xC6CFE0);
        case 's': return hexColor(0x8892A8);
        case 'M': return hexColor(0x5E6878);
        case 'm': return hexColor(0x383F4E);
        case 'B': return hexColor(0x3E7BFF);
        case 'b': return hexColor(0x2146A8);
        case 'C': return hexColor(0x7FE0FF);
        case 'c': return hexColor(0x2A98D0);
        case 'R': return hexColor(0xE03A3A);
        case 'r': return hexColor(0x8C1E2C);
        case 'A': return hexColor(0xFFC08C);
        case 'a': return hexColor(0xC9824E);
        case 'D': return hexColor(0x4A3C6A);
        case 'd': return hexColor(0x2A2140);
        case 'P': return hexColor(0x7A48B8);
        case 'p': return hexColor(0x4A2A78);
        case 'G': return hexColor(0xF2C23C);
        case 'g': return hexColor(0x9A701E);
        case 'Y': return hexColor(0xFFF08A);
        case 'O': return hexColor(0xF08A24);
        case 'F': return hexColor(0xFF5A1A);
        case 'E': return hexColor(0xFFF6D0);
        case 'N': return hexColor(0x62B84E);
        case 'n': return hexColor(0x2E7038);
        case 'L': return hexColor(0x9AE66A);
        case 'T': return hexColor(0x7A5230);
        case 't': return hexColor(0x4A301C);
        case 'U': return hexColor(0xA6784A);
        case 'H': return hexColor(0xE8E0D0);
        case 'V': return hexColor(0x5A3A8C);
        case 'v': return hexColor(0x33204E);
        default: return 0u;
    }
}

static void placeAscii(int x, int y, const char * const *rows, int h = 16, int w = 16) {
    for (int r = 0; r < h; ++r) {
        const char *s = rows[r];
        if (!s) continue;
        for (int c = 0; c < w && s[c] != '\0'; ++c) {
            uint32_t px = palPx(s[c]);
            if (px != 0u) apx(x + c, y + r, px);
        }
    }
}

/* ------------------------------------------------------------------ */
/* Floor / wall tiles (16x16)                                          */
/* ------------------------------------------------------------------ */
static void genStoneTile(RegionId id, int x, int y, uint32_t base, uint32_t mortar,
                         uint32_t light, int variant) {
    setRegion(id, x, y, 16, 16);
    for (int py = 0; py < 16; ++py) {
        for (int px = 0; px < 16; ++px) {
            bool grout = (py == 0 || py == 8 || ((py < 8) ? (px == 0) : (px == 8)));
            uint32_t c;
            if (grout) {
                c = shadeHex(mortar, (int)(hash2(px, py, 7 + variant) % 8) - 4);
            } else {
                int n = (int)(hash2(px, py, 31 + variant * 13) % 15) - 7;
                c = shadeHex(base, n);
                if (py == 1 || py == 9) c = shadeHex(light, n / 2);
                if (py == 7 || py == 15) c = shadeHex(base, n - 10);
            }
            apx(x + px, y + py, c);
        }
    }
}

static void genFloorTiles() {
    genStoneTile(REG_FLOOR_A, 0, 0, 0x3F4868, 0x232941, 0x566188, 0);
    genStoneTile(REG_FLOOR_B, 16, 0, 0x3C4564, 0x222840, 0x505B82, 1);
    genStoneTile(REG_FLOOR_MOSS, 32, 0, 0x3B4762, 0x222A3E, 0x4E5C84, 2);
    genStoneTile(REG_FLOOR_DARK, 48, 0, 0x30374F, 0x191D2C, 0x414A68, 3);
    genStoneTile(REG_CORRIDOR, 64, 0, 0x343B56, 0x1C2133, 0x495378, 4);

    /* Floor B cracks */
    aline(19, 10, 24, 15, hexColor(0x1A1F32), 1);
    aline(24, 15, 22, 20, hexColor(0x1A1F32), 1);
    aline(24, 15, 29, 17, hexColor(0x1A1F32), 1);

    /* Moss patches */
    acircle(36, 12, 4, hexColor(0x3A7A42, 210));
    acircle(38, 13, 2, hexColor(0x6FB84E, 220));
    acircle(44, 4, 2, hexColor(0x3A7A42, 200));
    apx(34, 10, hexColor(0x8FD060));
    apx(37, 11, hexColor(0x8FD060));

    /* Corridor subtle paving dots */
    for (int i = 0; i < 10; ++i) {
        int rx = (int)(hash2(i, 3, 99) % 14) + 1;
        int ry = (int)(hash2(i, 9, 51) % 14) + 1;
        apx(64 + rx, 0 + ry, hexColor(0x262C42));
    }
}

static void genWallTiles() {
    /* Wall top */
    setRegion(REG_WALL_TOP, 80, 0, 16, 16);
    for (int py = 0; py < 16; ++py) {
        for (int px = 0; px < 16; ++px) {
            uint32_t base = 0x232A44;
            int n = (int)(hash2(px, py, 55) % 11) - 5;
            bool mortar = (py == 0 || py == 8 || ((py < 8) ? (px == 0) : (px == 8)));
            uint32_t c;
            if (mortar) c = shadeHex(0x131829, n / 2);
            else {
                c = shadeHex(base, n);
                if (py == 1 || py == 9) c = shadeHex(0x37416A, n / 2);
                if (py == 7 || py == 15) c = shadeHex(base, n - 10);
            }
            apx(80 + px, py, c);
        }
    }

    /* Wall front face */
    setRegion(REG_WALL_FACE, 96, 0, 16, 16);
    for (int py = 0; py < 16; ++py) {
        for (int px = 0; px < 16; ++px) {
            uint32_t base = 0x3B466C;
            int n = (int)(hash2(px, py, 87) % 13) - 6;
            bool mortar = (py == 8 || ((py < 8) ? (px == 0) : (px == 8)));
            uint32_t c;
            if (mortar) c = shadeHex(0x191E33, n / 2);
            else c = shadeHex(base, n);
            if (py == 0) c = hexColor(0x1A2036);
            if (py == 1 || py == 2) c = shadeHex(0x6372A6, n / 2);
            if (py == 9) c = shadeHex(0x4E5B88, n / 2);
            if (py == 15) c = shadeHex(0x14172A, n / 4);
            apx(96 + px, py, c);
        }
    }

    /* Stone bricks relief on the face */
    afill(96 + 3, 4, 4, 3, hexColor(0x4A5885));
    afill(96 + 11, 4, 4, 3, hexColor(0x4A5885));
    afill(96 + 7, 11, 5, 3, hexColor(0x4A5885));
}

/* ------------------------------------------------------------------ */
/* Interactive / decoration tiles (16x16)                              */
/* ------------------------------------------------------------------ */
static void genGate() {
    int x = 112, y = 0;
    setRegion(REG_GATE, x, y, 16, 16);
    afill(x, y, 16, 16, hexColor(0x0C0F1C, 210));
    /* bars */
    for (int i = 0; i < 4; ++i) {
        int bx = x + 1 + i * 4;
        afill(bx, y, 3, 16, hexColor(0x1A1E2C));
        afill(bx + 1, y, 1, 16, hexColor(0x9AA6BE));
        afill(bx + 2, y + 2, 1, 12, hexColor(0x5C6478));
    }
    /* frame + cross bars */
    afill(x, y, 16, 2, hexColor(0x3A4358));
    afill(x, y, 16, 1, hexColor(0xB8C4DC));
    afill(x, y + 14, 16, 2, hexColor(0x2A3044));
    afill(x, y + 4, 16, 1, hexColor(0x4A5468));
    afill(x, y + 11, 16, 1, hexColor(0x4A5468));
    /* rivets */
    for (int i = 0; i < 4; ++i) apx(x + 2 + i * 4, y + 1, hexColor(0xFFE9A0));
}

static void genSpikes() {
    int x = 128, y = 0;
    setRegion(REG_SPIKE_DOWN, x, y, 16, 16);
    afill(x, y, 16, 16, hexColor(0x262C44));
    afill(x, y, 16, 1, hexColor(0x161A2B));
    afill(x, y + 15, 16, 1, hexColor(0x161A2B));
    for (int i = 0; i < 3; ++i) {
        int cx = x + 3 + i * 5;
        afill(cx - 1, y + 11, 3, 2, hexColor(0x11141F));
        afill(cx, y + 10, 1, 1, hexColor(0x6A748C));
    }

    x = 144;
    setRegion(REG_SPIKE_UP, x, y, 16, 16);
    afill(x, y, 16, 16, hexColor(0x262C44));
    afill(x, y, 16, 1, hexColor(0x161A2B));
    afill(x, y + 15, 16, 1, hexColor(0x161A2B));
    for (int i = 0; i < 3; ++i) {
        int cx = x + 3 + i * 5;
        int cy = y + 14;
        /* black outline triangle */
        for (int r = 0; r <= 12; ++r) {
            int half = r / 3;
            afill(cx - half, cy - r, half * 2 + 1, 1, hexColor(0x08080C));
        }
        for (int r = 1; r <= 10; ++r) {
            int half = (r - 1) / 3;
            afill(cx - half, cy - r, half * 2 + 1, 1, hexColor(0xC6CFE0));
            if (half >= 1) apx(cx + half, cy - r, hexColor(0x7A849C));
        }
        afill(cx - 1, cy - 9, 1, 6, hexColor(0xFFFFFF));
    }
}

static void genChestInto(RegionId closed, RegionId open, int x, int y, bool golden) {
    uint32_t wood = golden ? 0xE8B03C : 0x8A5A2C;
    uint32_t woodDark = golden ? 0x9A701E : 0x553218;
    uint32_t woodLight = golden ? 0xFFE27A : 0xB07A42;
    uint32_t band = golden ? 0xFFF2B0 : 0xD8A62E;
    uint32_t bandDark = golden ? 0xD8A62E : 0x8A6418;
    uint32_t black = 0x08080C;

    /* Closed */
    setRegion(closed, x, y, 16, 16);
    afill(x + 1, y + 4, 14, 11, hexColor(black));
    afill(x + 2, y + 5, 12, 3, hexColor(woodLight));
    afill(x + 2, y + 8, 12, 6, hexColor(wood));
    afill(x + 2, y + 12, 12, 1, hexColor(woodDark));
    afill(x + 1, y + 13, 14, 2, hexColor(black));
    /* golden corner bands */
    afill(x + 3, y + 5, 2, 9, hexColor(band));
    afill(x + 11, y + 5, 2, 9, hexColor(band));
    afill(x + 3, y + 12, 2, 1, hexColor(bandDark));
    afill(x + 11, y + 12, 2, 1, hexColor(bandDark));
    /* lid seam */
    afill(x + 2, y + 8, 12, 1, hexColor(woodDark));
    /* lock */
    afill(x + 7, y + 7, 2, 4, hexColor(0x08080C));
    apx(x + 7, y + 8, hexColor(0xE8E8F0));
    apx(x + 8, y + 8, hexColor(0x9AA4B8));
    apx(x + 7, y + 9, hexColor(0x3A4256));
    /* highlight */
    afill(x + 4, y + 5, 6, 1, hexColor(0xFFFFFF, 120));

    /* Open */
    int ox = x + 16, oy = y;
    setRegion(open, ox, oy, 16, 16);
    afill(ox + 1, oy + 9, 14, 6, hexColor(black));
    afill(ox + 2, oy + 10, 12, 4, hexColor(wood));
    afill(ox + 2, oy + 10, 12, 1, hexColor(woodDark));
    afill(ox + 2, oy + 13, 12, 1, hexColor(woodDark));
    afill(ox + 3, oy + 10, 2, 4, hexColor(band));
    afill(ox + 11, oy + 10, 2, 4, hexColor(band));
    /* dark interior + glow */
    afill(ox + 2, oy + 7, 12, 3, hexColor(0x140E0A));
    if (golden) {
        afill(ox + 4, oy + 7, 8, 2, hexColor(0xFFE27A));
        afill(ox + 6, oy + 6, 4, 1, hexColor(0xFFF8D0));
        apx(ox + 8, oy + 4, hexColor(0xFFFFFF));
        apx(ox + 6, oy + 5, hexColor(0xFFE27A));
        apx(ox + 10, oy + 5, hexColor(0xFFE27A));
    } else {
        afill(ox + 5, oy + 7, 6, 1, hexColor(0x4A6BC8));
        apx(ox + 8, oy + 6, hexColor(0x9FD0FF));
    }
    /* raised lid */
    afill(ox + 2, oy + 2, 12, 5, hexColor(black));
    afill(ox + 3, oy + 3, 10, 3, hexColor(woodDark));
    afill(ox + 3, oy + 3, 10, 1, hexColor(woodLight));
    afill(ox + 4, oy + 3, 2, 3, hexColor(band));
    afill(ox + 10, oy + 3, 2, 3, hexColor(band));
}

static void genProps() {
    genChestInto(REG_CHEST, REG_CHEST_OPEN, 0, 16, false);
    /* Golden chests live in free atlas row 80 (x=160..191) */
    genChestInto(REG_GOLD_CHEST, REG_GOLD_CHEST_OPEN, 160, 80, true);

    /* Red explosive barrel (free tile slot at 160,0) */
    int x = 160, y = 0;
    setRegion(REG_BARREL, x, y, 16, 16);
    afill(x + 2, y + 2, 12, 13, hexColor(0x08080C));
    afill(x + 1, y + 4, 14, 9, hexColor(0x08080C));
    afill(x + 3, y + 3, 10, 11, hexColor(0xC22A2A));
    afill(x + 2, y + 5, 12, 7, hexColor(0xC22A2A));
    afill(x + 4, y + 2, 8, 2, hexColor(0x7A1A1A));
    afill(x + 4, y + 2, 6, 1, hexColor(0xE05A4A));
    afill(x + 4, y + 4, 2, 8, hexColor(0xF06A5A));
    afill(x + 2, y + 5, 12, 2, hexColor(0x3A3644));
    afill(x + 2, y + 10, 12, 2, hexColor(0x3A3644));
    afill(x + 3, y + 5, 10, 1, hexColor(0x7A7688));
    afill(x + 3, y + 10, 10, 1, hexColor(0x7A7688));
    afill(x + 11, y + 4, 2, 8, hexColor(0x7A1A1A));
    apx(x + 7, y + 2, hexColor(0xFFE060));
    apx(x + 8, y + 1, hexColor(0xFF6A2A));

    /* Wooden crate (free tile slot at 176,0) */
    x = 176;
    setRegion(REG_CRATE, x, y, 16, 16);
    afill(x + 1, y + 2, 14, 13, hexColor(0x08080C));
    afill(x + 2, y + 3, 12, 11, hexColor(0x8A5A2C));
    afill(x + 2, y + 3, 12, 1, hexColor(0xC08A4E));
    afill(x + 2, y + 5, 12, 1, hexColor(0x5E3A1A));
    afill(x + 2, y + 11, 12, 1, hexColor(0x5E3A1A));
    afill(x + 2, y + 13, 12, 1, hexColor(0x553218));
    aline(x + 3, y + 4, x + 12, y + 13, hexColor(0x5E3A1A), 1);
    aline(x + 12, y + 4, x + 3, y + 13, hexColor(0x5E3A1A), 1);
    aline(x + 4, y + 5, x + 12, y + 12, hexColor(0xA8743E), 1);
    apx(x + 3, y + 4, hexColor(0xD8D0C0));
    apx(x + 12, y + 4, hexColor(0xD8D0C0));
    apx(x + 3, y + 13, hexColor(0xD8D0C0));
    apx(x + 12, y + 13, hexColor(0xD8D0C0));
}

static void genPortals() {
    for (int f = 0; f < 2; ++f) {
        int x = f == 0 ? 224 : 240, y = 0;
        setRegion(f == 0 ? REG_PORTAL0 : REG_PORTAL1, x, y, 16, 16);
        for (int py = -7; py <= 7; ++py) {
            for (int px = -7; px <= 7; ++px) {
                float d = sqrtf((float)(px * px + py * py));
                if (d > 7.2f) continue;
                float ang = atan2f((float)py, (float)px);
                float sw = sinf(ang * 3.0f + d * 0.9f - (float)f * 3.14159f);
                uint32_t c;
                if (d > 6.2f) c = hexColor(0x101A3A);
                else if (sw > 0.45f) c = hexColor(0xD8FBFF);
                else if (sw > 0.0f) c = hexColor(0x5FD0FF);
                else if (sw > -0.5f) c = hexColor(0x2A6AE0);
                else c = hexColor(0x1A2F8A);
                apx(x + 8 + px, y + 8 + py, c);
            }
        }
        acircle(x + 8, y + 8, 2, hexColor(0xE8FFFF));
    }
}

/* ------------------------------------------------------------------ */
/* Pickups, projectiles, particles (16x16 cells)                       */
/* ------------------------------------------------------------------ */
static void genPickupsAndFx() {
    int x, y;

    /* Player bullet */
    x = 32; y = 16;
    setRegion(REG_BULLET_PLAYER, x, y, 16, 16);
    acircle(x + 8, y + 8, 4, hexColor(0x08080C));
    acircle(x + 8, y + 8, 3, hexColor(0xFFE45A));
    acircle(x + 8, y + 8, 2, hexColor(0xFFF8B0));
    apx(x + 7, y + 7, hexColor(0xFFFFFF));

    /* Enemy red orb */
    x = 48;
    setRegion(REG_BULLET_ENEMY, x, y, 16, 16);
    acircle(x + 8, y + 8, 5, hexColor(0x08080C));
    acircle(x + 8, y + 8, 4, hexColor(0xE02A3A));
    acircle(x + 8, y + 8, 3, hexColor(0xFF6A4A));
    acircle(x + 8, y + 8, 1, hexColor(0xFFF0C0));
    apx(x + 6, y + 6, hexColor(0xFFFFFF));

    /* Flame ball */
    x = 64;
    setRegion(REG_BULLET_FLAME, x, y, 16, 16);
    acircle(x + 8, y + 8, 5, hexColor(0x7A1608));
    acircle(x + 8, y + 8, 4, hexColor(0xFF5A1A));
    acircle(x + 8, y + 9, 3, hexColor(0xFFA028));
    acircle(x + 8, y + 8, 2, hexColor(0xFFE45A));
    apx(x + 7, y + 7, hexColor(0xFFFFE0));

    /* Boss purple orb */
    x = 80;
    setRegion(REG_BULLET_BOSS, x, y, 16, 16);
    acircle(x + 8, y + 8, 6, hexColor(0x08080C));
    acircle(x + 8, y + 8, 5, hexColor(0x8A2AE0));
    acircle(x + 8, y + 8, 4, hexColor(0xD04AFF));
    acircle(x + 8, y + 8, 2, hexColor(0xFFC8FF));
    apx(x + 6, y + 6, hexColor(0xFFFFFF));

    /* Coin */
    x = 96;
    setRegion(REG_COIN, x, y, 16, 16);
    acircle(x + 8, y + 8, 6, hexColor(0x08080C));
    acircle(x + 8, y + 8, 5, hexColor(0xD89A1E));
    acircle(x + 8, y + 8, 4, hexColor(0xFFC83C));
    acircle(x + 8, y + 8, 2, hexColor(0xFFF08A));
    apx(x + 6, y + 5, hexColor(0xFFFFE0));
    afill(x + 8, y + 6, 1, 5, hexColor(0xFFE070));
    apx(x + 7, y + 10, hexColor(0xB87A14));

    /* Mana orb */
    x = 112;
    setRegion(REG_MANA, x, y, 16, 16);
    acircle(x + 8, y + 8, 5, hexColor(0x08080C));
    acircle(x + 8, y + 8, 4, hexColor(0x2A5AE0));
    acircle(x + 8, y + 8, 3, hexColor(0x4AA4FF));
    acircle(x + 8, y + 8, 1, hexColor(0xC8F0FF));
    apx(x + 6, y + 6, hexColor(0xFFFFFF));

    /* Heart */
    x = 128;
    setRegion(REG_HEART, x, y, 16, 16);
    {
        acircle(x + 6, y + 6, 3, hexColor(0x08080C));
        acircle(x + 10, y + 6, 3, hexColor(0x08080C));
        for (int r = 0; r < 9; ++r) {
            int half = (9 - r) / 2 + 1;
            afill(x + 8 - half, y + 7 + r, half * 2, 1, hexColor(0x08080C));
        }
        acircle(x + 6, y + 6, 2, hexColor(0xE02A3A));
        acircle(x + 10, y + 6, 2, hexColor(0xE02A3A));
        for (int r = 0; r < 7; ++r) {
            int half = (7 - r) / 2 + 1;
            afill(x + 8 - half, y + 7 + r, half * 2, 1, hexColor(0xE02A3A));
        }
        apx(x + 5, y + 5, hexColor(0xFF9A9A));
        apx(x + 9, y + 5, hexColor(0xFF9A9A));
        apx(x + 6, y + 6, hexColor(0xFFE0E0));
    }

    /* Shell casing (small region) */
    x = 144;
    setRegion(REG_SHELL, x + 6, y + 4, 4, 8);
    afill(x + 6, y + 4, 4, 8, hexColor(0x6A4A12));
    afill(x + 7, y + 5, 2, 6, hexColor(0xFFD24A));
    afill(x + 7, y + 5, 1, 2, hexColor(0xFFFFC0));

    /* Teleport effect */
    x = 160;
    setRegion(REG_TELEPORT, x, y, 16, 16);
    for (int py = -7; py <= 7; ++py) {
        for (int px = -7; px <= 7; ++px) {
            int d2 = px * px + py * py;
            if (d2 <= 49 && d2 >= 20) {
                uint32_t c = (d2 >= 40) ? hexColor(0xB84AFF) : hexColor(0xE8B8FF);
                if (((px + py) & 2) == 0) apx(x + 8 + px, y + 8 + py, c);
            }
        }
    }
    apx(x + 8, y + 8, hexColor(0xFFFFFF));
    apx(x + 4, y + 4, hexColor(0xFFFFFF));
    apx(x + 12, y + 12, hexColor(0xFFFFFF));

    /* Soft shadow */
    x = 176;
    setRegion(REG_SHADOW, x, y, 16, 16);
    aellipse(x + 8, y + 8, 7, 3, hexColor(0x000000, 105));

    /* Potion */
    x = 192;
    setRegion(REG_POTION, x, y, 16, 16);
    afill(x + 5, y + 2, 6, 2, hexColor(0x08080C));
    afill(x + 6, y + 2, 4, 1, hexColor(0x9AA4B8));
    afill(x + 4, y + 4, 8, 10, hexColor(0x08080C));
    afill(x + 5, y + 5, 6, 3, hexColor(0xD8E8F8));
    afill(x + 5, y + 9, 6, 4, hexColor(0xE03A3A));
    afill(x + 6, y + 8, 4, 1, hexColor(0xFF6A5A));
    afill(x + 6, y + 6, 2, 2, hexColor(0xFFFFFF));
    afill(x + 5, y + 13, 6, 1, hexColor(0x6A1A1A));

    /* Spark */
    x = 208;
    setRegion(REG_SPARK, x, y, 16, 16);
    acircle(x + 8, y + 8, 2, hexColor(0xFFFFFF));
    afill(x + 7, y + 2, 2, 4, hexColor(0xFFF08A));
    afill(x + 7, y + 10, 2, 4, hexColor(0xFFF08A));
    afill(x + 2, y + 7, 4, 2, hexColor(0xFFF08A));
    afill(x + 10, y + 7, 4, 2, hexColor(0xFFF08A));

    /* Muzzle flash */
    x = 224;
    setRegion(REG_MUZZLE, x, y, 16, 16);
    acircle(x + 8, y + 8, 5, hexColor(0xFF9A2A, 180));
    acircle(x + 8, y + 8, 3, hexColor(0xFFE45A));
    acircle(x + 8, y + 8, 1, hexColor(0xFFFFFF));
    afill(x + 7, y + 1, 2, 4, hexColor(0xFFE45A));
    afill(x + 7, y + 11, 2, 4, hexColor(0xFFE45A));

    /* Puff */
    x = 240;
    setRegion(REG_PUFF, x, y, 16, 16);
    acircle(x + 6, y + 9, 4, hexColor(0xCFD8E8, 160));
    acircle(x + 10, y + 7, 4, hexColor(0xCFD8E8, 120));
    acircle(x + 9, y + 10, 3, hexColor(0xFFFFFF, 130));
}

/* ------------------------------------------------------------------ */
/* Weapons (16x16, pointing right, grip near x=4,y=10)                 */
/* ------------------------------------------------------------------ */
static void genWeapons() {
    int y = 32;
    uint32_t K = hexColor(0x08080C);

    /* Bad Pistol */
    int x = 0;
    setRegion(REG_W_PISTOL, x, y, 16, 16);
    afill(x + 2, y + 8, 7, 7, K);
    afill(x + 3, y + 9, 5, 5, hexColor(0x4A5266));
    afill(x + 4, y + 11, 2, 2, hexColor(0x2E3444));
    afill(x + 4, y + 4, 11, 6, K);
    afill(x + 5, y + 5, 9, 4, hexColor(0x8A94AC));
    afill(x + 5, y + 5, 9, 1, hexColor(0xC8D0E0));
    afill(x + 5, y + 8, 9, 1, hexColor(0x5A6478));
    afill(x + 13, y + 6, 2, 2, hexColor(0x20242E));
    afill(x + 12, y + 4, 1, 2, hexColor(0x5A6478));
    apx(x + 7, y + 7, hexColor(0xE8ECF8));
    apx(x + 15, y + 6, hexColor(0x101218));

    /* AK-47 */
    x = 16;
    setRegion(REG_W_AK, x, y, 16, 16);
    afill(x, y + 7, 5, 4, K);
    afill(x + 1, y + 8, 3, 2, hexColor(0xB06A30));
    afill(x + 4, y + 5, 9, 6, K);
    afill(x + 5, y + 6, 8, 4, hexColor(0x4A5468));
    afill(x + 5, y + 6, 8, 1, hexColor(0x9AA6BE));
    afill(x + 6, y + 10, 3, 5, K);
    afill(x + 7, y + 10, 2, 4, hexColor(0x8A6A3A));
    afill(x + 3, y + 10, 3, 4, K);
    afill(x + 4, y + 10, 2, 3, hexColor(0x7A5230));
    afill(x + 12, y + 6, 4, 3, K);
    afill(x + 12, y + 7, 4, 1, hexColor(0x9AA6BE));
    afill(x + 10, y + 9, 3, 2, hexColor(0xB06A30));
    afill(x + 15, y + 6, 1, 1, hexColor(0x20242E));
    afill(x + 15, y + 8, 1, 1, hexColor(0x20242E));

    /* Shotgun */
    x = 32;
    setRegion(REG_W_SHOTGUN, x, y, 16, 16);
    afill(x, y + 7, 6, 5, K);
    afill(x + 1, y + 8, 4, 3, hexColor(0x9A5A2A));
    afill(x + 1, y + 8, 4, 1, hexColor(0xC8823E));
    afill(x + 5, y + 5, 6, 7, K);
    afill(x + 6, y + 6, 4, 5, hexColor(0x5E6878));
    afill(x + 10, y + 5, 5, 5, K);
    afill(x + 10, y + 6, 5, 1, hexColor(0xC8D0E0));
    afill(x + 10, y + 7, 5, 1, hexColor(0x101218));
    afill(x + 10, y + 8, 5, 1, hexColor(0x8A94AC));
    afill(x + 10, y + 9, 4, 1, hexColor(0x20242E));
    afill(x + 8, y + 11, 4, 2, K);
    afill(x + 9, y + 11, 2, 1, hexColor(0xC8823E));
    afill(x + 6, y + 11, 2, 3, hexColor(0x3A2A1A));

    /* Laser rifle */
    x = 48;
    setRegion(REG_W_LASER, x, y, 16, 16);
    afill(x + 2, y + 5, 11, 6, K);
    afill(x + 3, y + 6, 9, 4, hexColor(0x3A5A9A));
    afill(x + 3, y + 6, 9, 1, hexColor(0x9AD8FF));
    afill(x + 5, y + 7, 7, 2, hexColor(0x4FE0FF));
    afill(x + 13, y + 4, 3, 8, K);
    afill(x + 14, y + 5, 1, 6, hexColor(0x7FE8FF));
    afill(x + 4, y + 11, 4, 4, K);
    afill(x + 5, y + 11, 2, 3, hexColor(0x2A4A8A));
    afill(x + 8, y + 10, 2, 2, hexColor(0x8A94AC));
    afill(x + 10, y + 6, 1, 4, hexColor(0xE8FFFF));

    /* Knight's Sword */
    x = 64;
    setRegion(REG_W_SWORD, x, y, 16, 16);
    afill(x + 5, y + 3, 2, 11, K);
    afill(x + 5, y + 4, 1, 9, hexColor(0xF2C23C));
    afill(x + 1, y + 6, 5, 5, K);
    afill(x + 1, y + 7, 4, 3, hexColor(0x7A4A22));
    afill(x, y + 6, 2, 5, hexColor(0xF2C23C));
    afill(x + 6, y + 6, 10, 3, K);
    afill(x + 7, y + 6, 8, 1, hexColor(0xE8F0FF));
    afill(x + 7, y + 7, 8, 1, hexColor(0xB8C4DC));
    afill(x + 7, y + 8, 9, 1, hexColor(0x8892A8));
    afill(x + 14, y + 7, 2, 1, hexColor(0xFFFFFF));
    apx(x + 15, y + 8, hexColor(0xB8C4DC));
    apx(x + 12, y + 7, hexColor(0xFFFFFF));

    /* Staff of Flame */
    x = 80;
    setRegion(REG_W_STAFF, x, y, 16, 16);
    aline(x + 1, y + 9, x + 11, y + 9, K, 3);
    aline(x + 1, y + 9, x + 11, y + 9, hexColor(0x9A6232), 1);
    afill(x + 4, y + 8, 2, 3, hexColor(0x8A94AC));
    afill(x + 10, y + 3, 7, 8, K);
    afill(x + 11, y + 4, 5, 6, hexColor(0x9A6232));
    afill(x + 12, y + 5, 3, 4, hexColor(0xF2C23C));
    acircle(x + 13, y + 7, 2, hexColor(0xFF5A1A));
    afill(x + 13, y + 6, 1, 2, hexColor(0xFFF08A));
    apx(x + 14, y + 5, hexColor(0xFFF8C0));
}

/* ------------------------------------------------------------------ */
/* 5x7 bitmap font stored in the atlas at x=128..191, y=128..191        */
/* ------------------------------------------------------------------ */
struct Glyph {
    char ch;
    unsigned char rows[7];
};

static const Glyph kGlyphs[] = {
    {' ', {0,0,0,0,0,0,0}},
    {'!', {0x04,0x04,0x04,0x04,0x04,0x00,0x04}},
    {'\'',{0x0A,0x0A,0x00,0x00,0x00,0x00,0x00}},
    {'(', {0x02,0x04,0x08,0x08,0x08,0x04,0x02}},
    {')', {0x08,0x04,0x02,0x02,0x02,0x04,0x08}},
    {'+', {0x00,0x04,0x04,0x1F,0x04,0x04,0x00}},
    {',', {0x00,0x00,0x00,0x00,0x04,0x04,0x08}},
    {'-', {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}},
    {'.', {0x00,0x00,0x00,0x00,0x00,0x0C,0x0C}},
    {'/', {0x01,0x01,0x02,0x04,0x08,0x10,0x10}},
    {'0', {0x0E,0x11,0x13,0x15,0x19,0x11,0x0E}},
    {'1', {0x04,0x0C,0x04,0x04,0x04,0x04,0x0E}},
    {'2', {0x0E,0x11,0x01,0x02,0x04,0x08,0x1F}},
    {'3', {0x1F,0x02,0x04,0x02,0x01,0x11,0x0E}},
    {'4', {0x02,0x06,0x0A,0x12,0x1F,0x02,0x02}},
    {'5', {0x1F,0x10,0x1E,0x01,0x01,0x11,0x0E}},
    {'6', {0x06,0x08,0x10,0x1E,0x11,0x11,0x0E}},
    {'7', {0x1F,0x01,0x02,0x04,0x08,0x08,0x08}},
    {'8', {0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E}},
    {'9', {0x0E,0x11,0x11,0x0F,0x01,0x02,0x0C}},
    {':', {0x00,0x0C,0x0C,0x00,0x0C,0x0C,0x00}},
    {'<', {0x02,0x04,0x08,0x10,0x08,0x04,0x02}},
    {'=', {0x00,0x00,0x1F,0x00,0x1F,0x00,0x00}},
    {'>', {0x08,0x04,0x02,0x01,0x02,0x04,0x08}},
    {'?', {0x0E,0x11,0x01,0x02,0x04,0x00,0x04}},
    {'[', {0x0E,0x08,0x08,0x08,0x08,0x08,0x0E}},
    {']', {0x0E,0x02,0x02,0x02,0x02,0x02,0x0E}},
    {'_', {0x00,0x00,0x00,0x00,0x00,0x00,0x1F}},
    {'A', {0x0E,0x11,0x11,0x1F,0x11,0x11,0x11}},
    {'B', {0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E}},
    {'C', {0x0E,0x11,0x10,0x10,0x10,0x11,0x0E}},
    {'D', {0x1C,0x12,0x11,0x11,0x11,0x12,0x1C}},
    {'E', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F}},
    {'F', {0x1F,0x10,0x10,0x1E,0x10,0x10,0x10}},
    {'G', {0x0E,0x11,0x10,0x17,0x11,0x11,0x0F}},
    {'H', {0x11,0x11,0x11,0x1F,0x11,0x11,0x11}},
    {'I', {0x0E,0x04,0x04,0x04,0x04,0x04,0x0E}},
    {'J', {0x07,0x02,0x02,0x02,0x02,0x12,0x0C}},
    {'K', {0x11,0x12,0x14,0x18,0x14,0x12,0x11}},
    {'L', {0x10,0x10,0x10,0x10,0x10,0x10,0x1F}},
    {'M', {0x11,0x1B,0x15,0x15,0x11,0x11,0x11}},
    {'N', {0x11,0x11,0x19,0x15,0x13,0x11,0x11}},
    {'O', {0x0E,0x11,0x11,0x11,0x11,0x11,0x0E}},
    {'P', {0x1E,0x11,0x11,0x1E,0x10,0x10,0x10}},
    {'Q', {0x0E,0x11,0x11,0x11,0x15,0x12,0x0D}},
    {'R', {0x1E,0x11,0x11,0x1E,0x14,0x12,0x11}},
    {'S', {0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E}},
    {'T', {0x1F,0x04,0x04,0x04,0x04,0x04,0x04}},
    {'U', {0x11,0x11,0x11,0x11,0x11,0x11,0x0E}},
    {'V', {0x11,0x11,0x11,0x11,0x11,0x0A,0x04}},
    {'W', {0x11,0x11,0x11,0x15,0x15,0x1B,0x11}},
    {'X', {0x11,0x11,0x0A,0x04,0x0A,0x11,0x11}},
    {'Y', {0x11,0x11,0x0A,0x04,0x04,0x04,0x04}},
    {'Z', {0x1F,0x01,0x02,0x04,0x08,0x10,0x1F}},
};

static const unsigned char *glyphLookup(char c) {
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    for (unsigned int i = 0; i < sizeof(kGlyphs) / sizeof(kGlyphs[0]); ++i) {
        if (kGlyphs[i].ch == c) return kGlyphs[i].rows;
    }
    return 0;
}

static void genFont() {
    for (int c = 32; c < 96; ++c) {
        int idx = c - 32;
        int cellX = 128 + (idx % 8) * 8;
        int cellY = 128 + (idx / 8) * 8;
        const unsigned char *rows = glyphLookup((char)c);
        if (!rows) continue;
        for (int r = 0; r < 7; ++r) {
            for (int b = 0; b < 5; ++b) {
                if (rows[r] & (1 << (4 - b))) {
                    apx(cellX + 1 + b, cellY + r, 0xFFFFFFFFu);
                }
            }
        }
    }
}

static float textWidth(const char *text, float scale) {
    int n = 0;
    while (text[n] != '\0') n++;
    return (float)n * 6.0f * scale - (n > 0 ? scale : 0.0f);
}

/* Draws text. All glyphs live in the atlas font block. */
static void drawTextRaw(float x, float y, const char *text, float scale, uint32_t color) {
    float cx = x;
    for (const char *p = text; *p; ++p) {
        char c = *p;
        if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
        if (c < 32 || c > 95) c = ' ';
        int idx = c - 32;
        int cellX = 128 + (idx % 8) * 8;
        int cellY = 128 + (idx / 8) * 8;
        float u0 = invAtlas((float)(cellX + 1));
        float u1 = invAtlas((float)(cellX + 6));
        float v0 = invAtlas((float)cellY);
        float v1 = invAtlas((float)(cellY + 7));
        pushQuadUV(u0, v0, u1, v1, color,
                   cx, y, cx + 5.0f * scale, y,
                   cx + 5.0f * scale, y + 7.0f * scale, cx, y + 7.0f * scale);
        cx += 6.0f * scale;
    }
}

static void drawText(float x, float y, const char *text, float scale, uint32_t color) {
    uint32_t shadow = mkRGBA(5, 6, 12, 190);
    drawTextRaw(x + scale, y + scale, text, scale, shadow);
    drawTextRaw(x, y, text, scale, color);
}

static void drawTextCentered(float cx, float y, const char *text, float scale, uint32_t color) {
    drawText(cx - textWidth(text, scale) * 0.5f, y, text, scale, color);
}
