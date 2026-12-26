/*
 * gfx_chars.inc - hand-authored 16x16 character/enemy sprites and
 * procedural 32x32 boss sprites.
 */

static const char * const kKnight0[] = {
    "..KK........KK..",
    ".KWWK......KWWK.",
    ".KWSKKKKKKKKSWK.",
    "..KSSSSSSSSSSK..",
    ".KSSWWSSSSWWSSK.",
    ".KSSSSSSSSSSSSK.",
    ".KSKKKKKKKKKKSK.",
    ".KSKYYKKKKYYKSK.",
    ".KSKKKKKKKKKKSK.",
    "..KSSSSSSSSSSK..",
    ".KSSKBBBBBBKSSK.",
    ".KSSKBBBBBBKSSK.",
    ".KBBKBBBBBBKBBK.",
    ".KBBKbBBBBbKBBK.",
    ".KbbK.KbbK.KbbK.",
    "..KK..KKKK..KK.."
};

static const char * const kKnight1[] = {
    "..KK........KK..",
    ".KWWK......KWWK.",
    ".KWSKKKKKKKKSWK.",
    "..KSSSSSSSSSSK..",
    ".KSSWWSSSSWWSSK.",
    ".KSSSSSSSSSSSSK.",
    ".KSKKKKKKKKKKSK.",
    ".KSKYYKKKKYYKSK.",
    ".KSKKKKKKKKKKSK.",
    "..KSSSSSSSSSSK..",
    ".KSSKBBBBBBKSSK.",
    ".KBBKBBBBBBKBBK.",
    ".KBBKbBBBBbKBBK.",
    "..KbK.KBBK.KbK..",
    "..KK..KbbK..KK..",
    ".......KK......."
};

static const char * const kKnight2[] = {
    "..KK........KK..",
    ".KWWK......KWWK.",
    ".KWSKKKKKKKKSWK.",
    "..KSSSSSSSSSSK..",
    ".KSSWWSSSSWWSSK.",
    ".KSSSSSSSSSSSSK.",
    ".KSKKKKKKKKKKSK.",
    ".KSKYYKKKKYYKSK.",
    ".KSKKKKKKKKKKSK.",
    "..KSSSSSSSSSSK..",
    ".KSSKBBBBBBKSSK.",
    ".KSSKBBBBBBKSSK.",
    ".KBBKBBBBBBKBBK.",
    ".KbBKbBBBBbKBbK.",
    "..KbK.KbbK.KbK..",
    "..KK...KK...KK.."
};

static const char * const kRogue0[] = {
    ".....KKKKKK.....",
    "...KKDDDDDDKK...",
    "..KDDDDDDDDDDK..",
    ".KDDDDdDDDDdDDK.",
    ".KDDdKKKKKKdDDK.",
    ".KDDKAAEEAAKDDK.",
    ".KDDKAAAAAAKDDK.",
    ".KDDKrRRRRrKDDK.",
    "..KDDKrrrrKDDK..",
    ".KRRKDDDDDDKRRK.",
    ".KRRRKDDDDKRRRK.",
    ".KRRKKdDDdKKRRK.",
    ".KRK..KDDK..KRK.",
    "..KK..KDDK..KK..",
    "......KDDK......",
    ".....KK..KK....."
};

static const char * const kRogue1[] = {
    ".....KKKKKK.....",
    "...KKDDDDDDKK...",
    "..KDDDDDDDDDDK..",
    ".KDDDDdDDDDdDDK.",
    ".KDDdKKKKKKdDDK.",
    ".KDDKAAEEAAKDDK.",
    ".KDDKAAAAAAKDDK.",
    ".KDDKrRRRRrKDDK.",
    "..KDDKrrrrKDDK..",
    ".KRRKDDDDDDKRRK.",
    ".KRRRKDDDDKRRRK.",
    ".KRRKKdDDdKKRRK.",
    "..KRK.KDDK.KRK..",
    "..KK..KDDK..KK..",
    "......KDDK......",
    ".....KK..KK....."
};

static const char * const kRogue2[] = {
    ".....KKKKKK.....",
    "...KKDDDDDDKK...",
    "..KDDDDDDDDDDK..",
    ".KDDDDdDDDDdDDK.",
    ".KDDdKKKKKKdDDK.",
    ".KDDKAAEEAAKDDK.",
    ".KDDKAAAAAAKDDK.",
    ".KDDKrRRRRrKDDK.",
    "..KDDKrrrrKDDK..",
    ".KRRKDDDDDDKRRK.",
    ".KRRRKDDDDKRRRK.",
    ".KRRKKdDDdKKRRK.",
    "..KRK.KDDK.KRK..",
    "..K...KDDK...K..",
    "......KDDK......",
    ".....KK..KK....."
};

static const char * const kGoblinShooter0[] = {
    "..KK..KKKK..KK..",
    ".KNNKKNNNNKKNNK.",
    ".KNNNNNNNNNNNNK.",
    "..KNNNNNNNNNNK..",
    "..KNKYYKKYYKNK..",
    "..KNNKKKKKKNNK..",
    "...KNNNNNNNNK...",
    "..KTTTTTTTTTTK..",
    ".KTTtTTTTTTtTTK.",
    ".KTTtTTTTTTtTTK.",
    ".KNNKTTTTTTKNNK.",
    "..KKKTTTTTTKKK..",
    "....KNNNNNNK....",
    "....KNNKKNNK....",
    "....KNNK.KNNK...",
    "....KKK...KKK..."
};

static const char * const kGoblinShooter1[] = {
    "..KK..KKKK..KK..",
    ".KNNKKNNNNKKNNK.",
    ".KNNNNNNNNNNNNK.",
    "..KNNNNNNNNNNK..",
    "..KNKYYKKYYKNK..",
    "..KNNKKKKKKNNK..",
    "...KNNNNNNNNK...",
    "..KTTTTTTTTTTK..",
    ".KTTtTTTTTTtTTK.",
    ".KTTtTTTTTTtTTK.",
    ".KNNKTTTTTTKNNK.",
    "..KKKTTTTTTKKK..",
    "....KNNNNNNK....",
    "...KNNK..KNNK...",
    "..KNNK....KNNK..",
    "..KKK......KKK.."
};

static const char * const kGoblinSpear0[] = {
    "..KK..KKKK..KK..",
    ".KNNKKNNNNKKNNK.",
    ".KNNNNNNNNNNNNK.",
    "..KNNNNNNNNNNK..",
    "..KNKYYKKYYKNK..",
    "..KNNKKKKKKNNK..",
    "...KRRRRRRRRK...",
    "..KTTTTTTTTTTK..",
    ".KTTtTTTTTTtTTK.",
    ".KNNKTTTTTTKNNK.",
    ".KNNKTTTTTTKNNK.",
    "..KKKTTTTTTKKK..",
    "....KNNNNNNK....",
    "....KNNKKNNK....",
    "....KNNK.KNNK...",
    "....KKK...KKK..."
};

static const char * const kGoblinSpear1[] = {
    "..KK..KKKK..KK..",
    ".KNNKKNNNNKKNNK.",
    ".KNNNNNNNNNNNNK.",
    "..KNNNNNNNNNNK..",
    "..KNKYYKKYYKNK..",
    "..KNNKKKKKKNNK..",
    "...KRRRRRRRRK...",
    "..KTTTTTTTTTTK..",
    ".KTTtTTTTTTtTTK.",
    ".KNNKTTTTTTKNNK.",
    ".KNNKTTTTTTKNNK.",
    "..KKKTTTTTTKKK..",
    "....KNNNNNNK....",
    "...KNNK..KNNK...",
    "..KNNK....KNNK..",
    "..KKK......KKK.."
};

static const char * const kBoar0[] = {
    "................",
    "..KK........KK..",
    ".KTTK.KKKK.KTTK.",
    ".KTTTKTTTTKTTTK.",
    ".KTTTTTTTTTTTTK.",
    ".KTTTRRTTTTRRTTK",
    ".KTTTTTTTTTTTTK.",
    ".KTTKAAAAAAKTTK.",
    ".KTKKAAKKAAKKTTK",
    "..KTWTTTTTTWTK..",
    "..KTTtTTTTtTTK..",
    ".KTTTTTTTTTTTTK.",
    ".KTTtTTTTTTtTTK.",
    "..KTTTKKKKTTTK..",
    "..KTTK....KTTK..",
    "..KKKK....KKKK.."
};

static const char * const kBoar1[] = {
    "................",
    "..KK........KK..",
    ".KTTK.KKKK.KTTK.",
    ".KTTTKTTTTKTTTK.",
    ".KTTTTTTTTTTTTK.",
    ".KTTTRRTTTTRRTTK",
    ".KTTTTTTTTTTTTK.",
    ".KTTKAAAAAAKTTK.",
    ".KTKKAAKKAAKKTTK",
    "..KTWTTTTTTWTK..",
    "..KTTtTTTTtTTK..",
    ".KTTTTTTTTTTTTK.",
    ".KTTtTTTTTTtTTK.",
    "..KTTTKKKKTTTK..",
    ".KTTK......KTTK.",
    ".KKKK......KKKK."
};

static const char * const kTurret0[] = {
    "....KKKKKKKK....",
    "...KMMMMMMMMK...",
    "..KMmMMMMMMmMK..",
    "..KMMMKKKKMMMK..",
    "..KMMKRRRRKMMK..",
    "..KMMKRRRRKMMK..",
    "..KMMMKKKKMMMK..",
    "...KMMMMMMMMK...",
    "....KMMMMMMK....",
    ".....KMMMMK.....",
    "...KKKKKKKKKK...",
    "..KMMmMMMMmMMK..",
    "..KMMmMMMMmMMK..",
    ".KMMMmMMMMmMMMK.",
    ".KMMMMMMMMMMMMK.",
    ".KKKKKKKKKKKKKK."
};

static const char * const kTurret1[] = {
    "....KKKKKKKK....",
    "...KMMMMMMMMK...",
    "..KMmMMMMMMmMK..",
    "..KMMMKKKKMMMK..",
    "..KMMKYYYYKMMK..",
    "..KMMKYWWYKMMK..",
    "..KMMMKKKKMMMK..",
    "...KMMMMMMMMK...",
    "....KMMMMMMK....",
    ".....KMMMMK.....",
    "...KKKKKKKKKK...",
    "..KMMmMMMMmMMK..",
    "..KMMmMMMMmMMK..",
    ".KMMMmMMMMmMMMK.",
    ".KMMMMMMMMMMMMK.",
    ".KKKKKKKKKKKKKK."
};

static const char * const kShaman0[] = {
    "..K..KKKKKK..K..",
    ".KPK.KDDDDK.KPK.",
    ".KPPKKDDDDKKPPK.",
    ".KPPKDDDDDDKPPK.",
    "..KKEEEEEEEEKK..",
    "..KEKEKKKKEKEK..",
    "..KEEEEEEEEEEK..",
    "..KEKKKEEKKKEK..",
    "..KEEEEEEEEEEK..",
    "..KKEEEEEEEEKK..",
    ".KPPKDDDDDDKPPK.",
    ".KPPPPpPPpPPPPK.",
    ".KPPpPPPPPPpPPK.",
    "..KPPpPPPPpPPK..",
    "..KPPPKKKKPPPK..",
    "..KKKK....KKKK.."
};

static const char * const kShaman1[] = {
    "..K..KKKKKK..K..",
    ".KPK.KDDDDK.KPK.",
    ".KPPKKDDDDKKPPK.",
    ".KPPKDDDDDDKPPK.",
    "..KKEEEEEEEEKK..",
    "..KEKEKKKKEKEK..",
    "..KEEEEEEEEEEK..",
    "..KEKKKEEKKKEK..",
    "..KEEEEEEEEEEK..",
    "..KKEEEEEEEEKK..",
    ".KPPKDDDDDDKPPK.",
    ".KPPPPpPPpPPPPK.",
    ".KPPpPPPPPPpPPK.",
    "..KPPpPPPPpPPK..",
    "..KPPPKKKKPPPK..",
    "...KKK....KKK..."
};

/* ------------------------------------------------------------------ */
/* Procedural boss sprites (32x32)                                     */
/* ------------------------------------------------------------------ */
static void genSlimeBoss(int ox, int oy, int frame) {
    int cx = ox + 16;
    int cy = oy + (frame == 0 ? 20 : 22);
    int rx = frame == 0 ? 12 : 13;
    int ry = frame == 0 ? 10 : 8;
    uint32_t outline = hexColor(0x08080C);
    uint32_t base = hexColor(0x4FB84A);
    uint32_t dark = hexColor(0x2E7038);
    uint32_t light = hexColor(0x9AE66A);
    uint32_t bright = hexColor(0xD8FFA0);

    /* Crown behind the blob top */
    int topY = cy - ry;
    for (int i = 0; i < 5; ++i) {
        int bx = cx - 8 + i * 4;
        int tip = (i % 2 == 0) ? 3 : 1;
        for (int r = 0; r < 6; ++r) {
            int w = (r < 2) ? 1 : 4;
            int x = bx + (4 - w) / 2;
            for (int k = 0; k < w; ++k) {
                uint32_t c = outline;
                if (r > 0 && r < 5 && k > 0 && k < w - 1) c = hexColor(0xF2C23C);
                apx(x + k, topY - 6 - tip + r, c);
            }
        }
    }
    afill(cx - 9, topY - 2, 18, 4, outline);
    afill(cx - 8, topY - 1, 16, 2, hexColor(0xF2C23C));
    afill(cx - 8, topY - 1, 16, 1, hexColor(0xFFE27A));
    apx(cx - 6, topY, hexColor(0xE03A3A));
    apx(cx, topY, hexColor(0x3E7BFF));
    apx(cx + 6, topY, hexColor(0xE03A3A));

    /* Body */
    aellipse(cx, cy, rx + 1, ry + 1, outline);
    aellipse(cx, cy - 1, rx, ry, base);
    /* dark lower rim */
    for (int yy = 1; yy <= ry; ++yy) {
        int y = cy - 1 + yy;
        for (int xx = -rx + 2; xx <= rx - 2; ++xx) {
            float dx = (float)xx / (float)rx;
            float dy = (float)yy / (float)ry;
            if (dx * dx + dy * dy <= 1.0f && yy > ry - 4 && (xx + yy) % 2 == 0) {
                apx(cx + xx, y, dark);
            }
        }
    }
    /* highlight bubble */
    aellipse(cx - 5, cy - 5, 4, 3, light);
    aellipse(cx - 6, cy - 6, 2, 1, bright);
    apx(cx + 5, cy - 4, light);
    apx(cx + 6, cy - 3, light);
    /* bubbles inside */
    acircle(cx + 5, cy + 3, 1, dark);
    acircle(cx - 2, cy + 4, 1, dark);

    /* Eyes */
    int ey = cy - 3;
    aellipse(cx - 5, ey, 3, 3, outline);
    aellipse(cx + 5, ey, 3, 3, outline);
    aellipse(cx - 5, ey, 2, 2, hexColor(0xFFFFFF));
    aellipse(cx + 5, ey, 2, 2, hexColor(0xFFFFFF));
    afill(cx - 6, ey - 1, 2, 3, outline);
    afill(cx + 4, ey - 1, 2, 3, outline);
    apx(cx - 4, ey - 1, hexColor(0xFFFFFF));
    apx(cx + 6, ey - 1, hexColor(0xFFFFFF));
    /* angry brows */
    aline(cx - 8, ey - 5, cx - 3, ey - 4, outline, 2);
    aline(cx + 8, ey - 5, cx + 3, ey - 4, outline, 2);

    /* Mouth + fangs */
    int my = cy + 3;
    afill(cx - 4, my, 8, 1, outline);
    afill(cx - 3, my + 1, 6, 2, outline);
    afill(cx - 2, my + 1, 4, 1, hexColor(0x7A1A2A));
    apx(cx - 3, my + 1, hexColor(0xFFFFFF));
    apx(cx + 2, my + 1, hexColor(0xFFFFFF));
    apx(cx - 1, my + 2, hexColor(0xFF9AA8));
}

static void genColossusBoss(int ox, int oy, int frame) {
    uint32_t K = hexColor(0x08080C);
    uint32_t steel = hexColor(0x4A5470);
    uint32_t steelL = hexColor(0x8A98B8);
    uint32_t steelD = hexColor(0x2A3148);
    uint32_t gold = hexColor(0xF2C23C);
    uint32_t goldD = hexColor(0x9A701E);
    uint32_t cape = hexColor(0x6A2A9A);
    uint32_t capeD = hexColor(0x3E1860);
    uint32_t eyeC = frame == 0 ? hexColor(0xFF3A2A) : hexColor(0xFFE45A);
    int bob = frame == 0 ? 0 : 1;

    int bx = ox, by = oy;

    /* Cape */
    afill(bx + 5, by + 12 + bob, 22, 19 - bob, K);
    afill(bx + 6, by + 13 + bob, 20, 17 - bob, cape);
    afill(bx + 6, by + 13 + bob, 4, 17 - bob, capeD);
    for (int i = 0; i < 6; ++i) apx(bx + 8 + i * 3, by + 30, K);

    /* Legs / boots */
    afill(bx + 8, by + 25, 7, 6, K);
    afill(bx + 9, by + 25, 5, 5, steelD);
    afill(bx + 17, by + 25, 7, 6, K);
    afill(bx + 18, by + 25, 5, 5, steelD);
    afill(bx + 8, by + 29, 7, 2, hexColor(0x1A1E2C));
    afill(bx + 17, by + 29, 7, 2, hexColor(0x1A1E2C));

    /* Torso */
    afill(bx + 7, by + 12 + bob, 18, 15, K);
    afill(bx + 8, by + 13 + bob, 16, 13, steel);
    afill(bx + 9, by + 14 + bob, 6, 9, steelL);
    afill(bx + 10, by + 15 + bob, 3, 5, hexColor(0xB8C4DC));
    afill(bx + 20, by + 14 + bob, 4, 11, steelD);
    /* gold emblem on chest */
    afill(bx + 13, by + 16 + bob, 6, 6, K);
    afill(bx + 14, by + 17 + bob, 4, 4, gold);
    afill(bx + 15, by + 18 + bob, 2, 2, hexColor(0xFFF2B0));
    /* belt */
    afill(bx + 8, by + 23 + bob, 16, 3, K);
    afill(bx + 9, by + 24 + bob, 14, 1, gold);
    afill(bx + 15, by + 23 + bob, 2, 3, goldD);

    /* Shoulder pads */
    acircle(bx + 5, by + 15 + bob, 5, K);
    acircle(bx + 5, by + 15 + bob, 4, steel);
    acircle(bx + 4, by + 14 + bob, 2, steelL);
    acircle(bx + 5, by + 9 + bob, 2, K);
    afill(bx + 4, by + 9 + bob, 2, 2, steelL);
    acircle(bx + 27, by + 15 + bob, 5, K);
    acircle(bx + 27, by + 15 + bob, 4, steel);
    acircle(bx + 26, by + 14 + bob, 2, steelL);
    acircle(bx + 27, by + 9 + bob, 2, K);
    afill(bx + 26, by + 9 + bob, 2, 2, steelL);

    /* Helmet */
    afill(bx + 10, by + 3 + bob, 13, 11, K);
    afill(bx + 11, by + 4 + bob, 11, 9, steel);
    afill(bx + 12, by + 5 + bob, 4, 5, steelL);
    afill(bx + 20, by + 5 + bob, 2, 7, steelD);
    /* visor */
    afill(bx + 12, by + 8 + bob, 9, 3, K);
    afill(bx + 13, by + 9 + bob, 2, 1, eyeC);
    afill(bx + 18, by + 9 + bob, 2, 1, eyeC);
    /* horns */
    for (int r = 0; r < 6; ++r) {
        int w = r < 3 ? 1 : 3;
        int lx = bx + 8 + (r < 3 ? r : 0);
        int rx2 = bx + 22 + (r < 3 ? 2 - r : 0);
        for (int k = 0; k < w; ++k) {
            apx(lx + k, by + 5 + bob - r, K);
            apx(rx2 + k, by + 5 + bob - r, K);
        }
    }
    apx(bx + 10, by + 3 + bob, gold);
    apx(bx + 10, by + 4 + bob, gold);
    apx(bx + 22, by + 3 + bob, gold);
    apx(bx + 22, by + 4 + bob, gold);

    /* Shield (left hand) */
    int shx = bx + 2, shy = by + 19 + bob;
    afill(shx, shy, 8, 10, K);
    afill(shx + 1, shy + 1, 6, 7, steel);
    afill(shx + 2, shy + 2, 4, 5, steelL);
    afill(shx + 3, shy + 3, 2, 3, gold);
    afill(shx + 1, shy + 8, 6, 2, K);
    /* Sword (right hand) */
    int swx = bx + 26, swy = by + 4 + bob;
    afill(swx, swy, 3, 23, K);
    afill(swx + 1, swy + 1, 1, 21, hexColor(0xE8F0FF));
    afill(swx, swy + 15, 5, 2, K);
    afill(swx + 1, swy + 15, 3, 1, gold);
    afill(swx + 1, swy + 21, 1, 2, goldD);
}

static void genBosssprites() {
    setRegion(REG_SLIME0, 0, 64, 32, 32);
    genSlimeBoss(0, 64, 0);
    setRegion(REG_SLIME1, 32, 64, 32, 32);
    genSlimeBoss(32, 64, 1);
    setRegion(REG_COLOSSUS0, 64, 64, 32, 32);
    genColossusBoss(64, 64, 0);
    setRegion(REG_COLOSSUS1, 96, 64, 32, 32);
    genColossusBoss(96, 64, 1);

    /* Boss orb 16x16 at (128,64) */
    int x = 128, y = 64;
    setRegion(REG_BOSS_ORB, x, y, 16, 16);
    acircle(x + 8, y + 8, 7, hexColor(0x08080C));
    acircle(x + 8, y + 8, 6, hexColor(0x5A1EA8));
    acircle(x + 8, y + 8, 5, hexColor(0xB04AFF));
    acircle(x + 8, y + 8, 3, hexColor(0xFF9AFF));
    acircle(x + 8, y + 8, 1, hexColor(0xFFFFFF));
}

static void genCharacters() {
    placeAscii(0, 48, kKnight0);
    placeAscii(16, 48, kKnight1);
    placeAscii(32, 48, kKnight2);
    setRegion(REG_KNIGHT0, 0, 48, 16, 16);
    setRegion(REG_KNIGHT1, 16, 48, 16, 16);
    setRegion(REG_KNIGHT2, 32, 48, 16, 16);

    placeAscii(48, 48, kRogue0);
    placeAscii(64, 48, kRogue1);
    placeAscii(80, 48, kRogue2);
    setRegion(REG_ROGUE0, 48, 48, 16, 16);
    setRegion(REG_ROGUE1, 64, 48, 16, 16);
    setRegion(REG_ROGUE2, 80, 48, 16, 16);

    placeAscii(96, 48, kGoblinShooter0);
    placeAscii(112, 48, kGoblinShooter1);
    setRegion(REG_GOBLIN_SHOOTER0, 96, 48, 16, 16);
    setRegion(REG_GOBLIN_SHOOTER1, 112, 48, 16, 16);

    placeAscii(128, 48, kGoblinSpear0);
    placeAscii(144, 48, kGoblinSpear1);
    setRegion(REG_GOBLIN_SPEAR0, 128, 48, 16, 16);
    setRegion(REG_GOBLIN_SPEAR1, 144, 48, 16, 16);

    placeAscii(160, 48, kBoar0);
    placeAscii(176, 48, kBoar1);
    setRegion(REG_BOAR0, 160, 48, 16, 16);
    setRegion(REG_BOAR1, 176, 48, 16, 16);

    placeAscii(192, 48, kTurret0);
    placeAscii(208, 48, kTurret1);
    setRegion(REG_TURRET0, 192, 48, 16, 16);
    setRegion(REG_TURRET1, 208, 48, 16, 16);

    placeAscii(224, 48, kShaman0);
    placeAscii(240, 48, kShaman1);
    setRegion(REG_SHAMAN0, 224, 48, 16, 16);
    setRegion(REG_SHAMAN1, 240, 48, 16, 16);

    genBosssprites();
}

static void generateAtlas() {
    for (int i = 0; i < ATLAS_SIZE * ATLAS_SIZE; ++i) g_atlas[i] = 0u;
    genFloorTiles();
    genWallTiles();
    genGate();
    genSpikes();
    genProps();
    genPortals();
    genPickupsAndFx();
    genWeapons();
    genFont();
    genCharacters();
    apx(255, 255, 0xFFFFFFFFu);
}
