/*
 * main.cpp - Soul Knight PSP-3008 Prototype Entry Point
 *
 * Clean, self-contained PSPSDK program that boots on real hardware and
 * PPSSPP. Draws a small Soul Knight style dungeon room with the knight,
 * enemies, bullets and a HUD using GU sprites (no textures required).
 */

#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <psppower.h>

#include <math.h>

PSP_MODULE_INFO("SoulKnightPSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-2048);

#define SCR_W 480
#define SCR_H 272
#define MAX_VERTS 4096

static unsigned int __attribute__((aligned(16))) g_displayList[65536];

struct Vertex {
    unsigned int color;
    float x, y, z;
};

static Vertex g_verts[MAX_VERTS];
static int g_vertexCount = 0;

static unsigned int rgba(int r, int g, int b, int a) {
    if (r < 0) r = 0; if (r > 255) r = 255;
    if (g < 0) g = 0; if (g > 255) g = 255;
    if (b < 0) b = 0; if (b > 255) b = 255;
    if (a < 0) a = 0; if (a > 255) a = 255;
    return ((unsigned int)a << 24) | ((unsigned int)b << 16) |
           ((unsigned int)g << 8) | (unsigned int)r;
}

static void flushSprites() {
    if (g_vertexCount > 0) {
        sceGuDrawArray(GU_SPRITES, GU_COLOR_8888 | GU_VERTEX_32BITF | GU_TRANSFORM_2D,
                       g_vertexCount, 0, g_verts);
        g_vertexCount = 0;
    }
}

static void rect(float x, float y, float w, float h, unsigned int color) {
    if (g_vertexCount + 2 > MAX_VERTS) flushSprites();
    g_verts[g_vertexCount].color = color;
    g_verts[g_vertexCount].x = x;
    g_verts[g_vertexCount].y = y;
    g_verts[g_vertexCount].z = 0.0f;
    g_vertexCount++;
    g_verts[g_vertexCount].color = color;
    g_verts[g_vertexCount].x = x + w;
    g_verts[g_vertexCount].y = y + h;
    g_verts[g_vertexCount].z = 0.0f;
    g_vertexCount++;
}

static void frameRect(float x, float y, float w, float h, float t, unsigned int color) {
    rect(x, y, w, t, color);
    rect(x, y + h - t, w, t, color);
    rect(x, y + t, t, h - 2 * t, color);
    rect(x + w - t, y + t, t, h - 2 * t, color);
}

/* ------------------------------------------------------------------ */
/* Tiny 5x7 bitmap font (uppercase, digits and a few symbols)          */
/* ------------------------------------------------------------------ */
struct Glyph {
    char ch;
    unsigned char rows[7];
};

static const Glyph kFont[] = {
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
    {':', {0x00,0x04,0x04,0x00,0x04,0x04,0x00}},
    {'!', {0x04,0x04,0x04,0x04,0x04,0x00,0x04}},
    {'-', {0x00,0x00,0x00,0x1F,0x00,0x00,0x00}},
    {'/', {0x01,0x01,0x02,0x04,0x08,0x10,0x10}},
    {' ', {0x00,0x00,0x00,0x00,0x00,0x00,0x00}},
};

static const unsigned char *findGlyph(char c) {
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    for (unsigned int i = 0; i < sizeof(kFont) / sizeof(kFont[0]); ++i) {
        if (kFont[i].ch == c) return kFont[i].rows;
    }
    return 0;
}

static void drawText(float x, float y, const char *text, float scale, unsigned int color) {
    for (; *text; ++text, x += 6.0f * scale) {
        const unsigned char *rows = findGlyph(*text);
        if (!rows) continue;
        for (int r = 0; r < 7; ++r) {
            for (int c = 0; c < 5; ++c) {
                if (rows[r] & (1 << (4 - c))) {
                    rect(x + c * scale, y + r * scale, scale, scale, color);
                }
            }
        }
    }
}

/* ------------------------------------------------------------------ */
/* Exit callbacks (Home button)                                        */
/* ------------------------------------------------------------------ */
static int exitCallback(int arg1, int arg2, void *common) {
    (void)arg1; (void)arg2; (void)common;
    sceKernelExitGame();
    return 0;
}

static int callbackThread(SceSize args, void *argp) {
    (void)args; (void)argp;
    int cbid = sceKernelCreateCallback("Exit Callback", exitCallback, 0);
    sceKernelRegisterExitCallback(cbid);
    sceKernelSleepThreadCB();
    return 0;
}

static void setupCallbacks() {
    int thid = sceKernelCreateThread("update_thread", callbackThread, 0x11, 0xFA0, 0, 0);
    if (thid >= 0) sceKernelStartThread(thid, 0, 0);
}

/* ------------------------------------------------------------------ */
/* Game state (static pools only, zero heap allocation)                */
/* ------------------------------------------------------------------ */
#define MAX_ENEMIES 6
#define MAX_BULLETS 16
#define MAX_COINS 8

struct Enemy {
    float x, y, vx, vy;
    int hp;
    bool alive;
};

struct Bullet {
    float x, y, vx, vy;
    bool active;
};

struct Coin {
    float x, y;
};

static Enemy g_enemies[MAX_ENEMIES];
static Bullet g_bullets[MAX_BULLETS];
static Coin g_coins[MAX_COINS];

static float g_playerX = 240.0f;
static float g_playerY = 136.0f;
static int g_playerHp = 6;
static int g_playerMaxHp = 6;
static int g_coinCount = 0;
static float g_elapsed = 0.0f;

static unsigned int g_rngState = 0x12345678u;
static unsigned int nextRand() {
    unsigned int x = g_rngState;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    g_rngState = x;
    return x;
}
static float randRange(float lo, float hi) {
    return lo + (hi - lo) * (float)(nextRand() & 0xFFFF) / 65535.0f;
}

static void spawnEnemy(int i) {
    g_enemies[i].x = randRange(70.0f, 410.0f);
    g_enemies[i].y = randRange(60.0f, 210.0f);
    g_enemies[i].vx = randRange(-40.0f, 40.0f);
    g_enemies[i].vy = randRange(-40.0f, 40.0f);
    g_enemies[i].hp = 3;
    g_enemies[i].alive = true;
    if (fabsf(g_enemies[i].vx) < 15.0f) g_enemies[i].vx = 30.0f;
    if (fabsf(g_enemies[i].vy) < 15.0f) g_enemies[i].vy = -25.0f;
}

static void initGame() {
    g_playerX = 240.0f;
    g_playerY = 150.0f;
    g_playerHp = g_playerMaxHp;
    g_coinCount = 0;
    for (int i = 0; i < MAX_ENEMIES; ++i) spawnEnemy(i);
    for (int i = 0; i < MAX_BULLETS; ++i) g_bullets[i].active = false;
    for (int i = 0; i < MAX_COINS; ++i) {
        g_coins[i].x = 80.0f + i * 45.0f;
        g_coins[i].y = 60.0f + (i % 2) * 150.0f;
    }
}

static void fireBullet() {
    for (int i = 0; i < MAX_BULLETS; ++i) {
        if (!g_bullets[i].active) {
            g_bullets[i].x = g_playerX;
            g_bullets[i].y = g_playerY;
            g_bullets[i].vx = 0.0f;
            g_bullets[i].vy = -260.0f;
            g_bullets[i].active = true;
            break;
        }
    }
}

static bool circleHit(float ax, float ay, float ar, float bx, float by, float br) {
    float dx = ax - bx, dy = ay - by;
    float rr = ar + br;
    return dx * dx + dy * dy <= rr * rr;
}

static void updateGame(float dt, const SceCtrlData &pad) {
    g_elapsed += dt;

    const float speed = 130.0f;
    float mx = 0.0f, my = 0.0f;
    if (pad.Lx < 100) mx -= 1.0f;
    if (pad.Lx > 155) mx += 1.0f;
    if (pad.Ly < 100) my -= 1.0f;
    if (pad.Ly > 155) my += 1.0f;
    if (pad.Buttons & PSP_CTRL_LEFT)  mx -= 1.0f;
    if (pad.Buttons & PSP_CTRL_RIGHT) mx += 1.0f;
    if (pad.Buttons & PSP_CTRL_UP)    my -= 1.0f;
    if (pad.Buttons & PSP_CTRL_DOWN)  my += 1.0f;

    g_playerX += mx * speed * dt;
    g_playerY += my * speed * dt;
    if (g_playerX < 36.0f) g_playerX = 36.0f;
    if (g_playerX > SCR_W - 36.0f) g_playerX = SCR_W - 36.0f;
    if (g_playerY < 36.0f) g_playerY = 36.0f;
    if (g_playerY > SCR_H - 36.0f) g_playerY = SCR_H - 36.0f;

    static unsigned int prevButtons = 0;
    unsigned int pressed = pad.Buttons & ~prevButtons;
    if (pressed & PSP_CTRL_CROSS) fireBullet();
    prevButtons = pad.Buttons;

    for (int i = 0; i < MAX_BULLETS; ++i) {
        if (!g_bullets[i].active) continue;
        g_bullets[i].x += g_bullets[i].vx * dt;
        g_bullets[i].y += g_bullets[i].vy * dt;
        if (g_bullets[i].y < 28.0f) g_bullets[i].active = false;
    }

    for (int i = 0; i < MAX_ENEMIES; ++i) {
        if (!g_enemies[i].alive) continue;
        g_enemies[i].x += g_enemies[i].vx * dt;
        g_enemies[i].y += g_enemies[i].vy * dt;
        if (g_enemies[i].x < 32.0f) { g_enemies[i].x = 32.0f; g_enemies[i].vx = -g_enemies[i].vx; }
        if (g_enemies[i].x > SCR_W - 32.0f) { g_enemies[i].x = SCR_W - 32.0f; g_enemies[i].vx = -g_enemies[i].vx; }
        if (g_enemies[i].y < 32.0f) { g_enemies[i].y = 32.0f; g_enemies[i].vy = -g_enemies[i].vy; }
        if (g_enemies[i].y > SCR_H - 32.0f) { g_enemies[i].y = SCR_H - 32.0f; g_enemies[i].vy = -g_enemies[i].vy; }

        for (int b = 0; b < MAX_BULLETS; ++b) {
            if (!g_bullets[b].active) continue;
            if (circleHit(g_bullets[b].x, g_bullets[b].y, 3.0f,
                          g_enemies[i].x, g_enemies[i].y, 12.0f)) {
                g_bullets[b].active = false;
                g_enemies[i].hp--;
                if (g_enemies[i].hp <= 0) {
                    g_enemies[i].alive = false;
                    g_coinCount++;
                    spawnEnemy(i);
                }
                break;
            }
        }

        if (circleHit(g_playerX, g_playerY, 10.0f, g_enemies[i].x, g_enemies[i].y, 12.0f)) {
            static float damageCooldown = 0.0f;
            if (g_elapsed > damageCooldown) {
                damageCooldown = g_elapsed + 0.8f;
                g_playerHp--;
                if (g_playerHp <= 0) initGame();
            }
        }
    }

    for (int i = 0; i < MAX_COINS; ++i) {
        if (g_coins[i].x < -100.0f) continue;
        if (circleHit(g_playerX, g_playerY, 12.0f, g_coins[i].x, g_coins[i].y, 8.0f)) {
            g_coins[i].x = -200.0f;
            g_coinCount++;
        }
    }
}

static void renderGame() {
    /* Dungeon floor */
    rect(0.0f, 0.0f, SCR_W, SCR_H, rgba(22, 24, 38, 255));
    rect(20.0f, 22.0f, SCR_W - 40.0f, SCR_H - 44.0f, rgba(46, 54, 84, 255));
    frameRect(20.0f, 22.0f, SCR_W - 40.0f, SCR_H - 44.0f, 4.0f, rgba(12, 14, 24, 255));

    /* Floor tile grid */
    for (int tx = 0; tx < 11; ++tx) {
        for (int ty = 0; ty < 6; ++ty) {
            unsigned int col = ((tx + ty) & 1) ? rgba(52, 62, 96, 255) : rgba(44, 52, 82, 255);
            rect(24.0f + tx * 40.0f, 26.0f + ty * 40.0f, 36.0f, 36.0f, col);
        }
    }

    /* Coins */
    for (int i = 0; i < MAX_COINS; ++i) {
        if (g_coins[i].x < 0.0f) continue;
        rect(g_coins[i].x - 5.0f, g_coins[i].y - 5.0f, 10.0f, 10.0f, rgba(255, 204, 48, 255));
        rect(g_coins[i].x - 2.0f, g_coins[i].y - 2.0f, 4.0f, 4.0f, rgba(255, 240, 150, 255));
    }

    /* Enemies */
    for (int i = 0; i < MAX_ENEMIES; ++i) {
        if (!g_enemies[i].alive) continue;
        float x = g_enemies[i].x, y = g_enemies[i].y;
        rect(x - 12.0f, y - 12.0f, 24.0f, 24.0f, rgba(150, 36, 56, 255));
        rect(x - 8.0f, y - 8.0f, 16.0f, 16.0f, rgba(214, 72, 88, 255));
        rect(x - 6.0f, y - 5.0f, 4.0f, 4.0f, rgba(255, 240, 200, 255));
        rect(x + 2.0f, y - 5.0f, 4.0f, 4.0f, rgba(255, 240, 200, 255));
    }

    /* Bullets */
    for (int i = 0; i < MAX_BULLETS; ++i) {
        if (!g_bullets[i].active) continue;
        rect(g_bullets[i].x - 3.0f, g_bullets[i].y - 7.0f, 6.0f, 14.0f, rgba(120, 220, 255, 255));
    }

    /* Player knight */
    float px = g_playerX, py = g_playerY;
    rect(px - 12.0f, py - 13.0f, 24.0f, 26.0f, rgba(40, 84, 190, 255));
    rect(px - 8.0f, py - 9.0f, 16.0f, 18.0f, rgba(92, 154, 240, 255));
    rect(px - 5.0f, py - 5.0f, 4.0f, 4.0f, rgba(255, 240, 190, 255));
    rect(px + 1.0f, py - 5.0f, 4.0f, 4.0f, rgba(255, 240, 190, 255));
    rect(px - 2.0f, py - 16.0f, 4.0f, 5.0f, rgba(255, 210, 64, 255));

    /* HUD top bar */
    rect(0.0f, 0.0f, SCR_W, 22.0f, rgba(8, 10, 18, 200));
    drawText(8.0f, 5.0f, "SOUL KNIGHT", 1.0f, rgba(255, 224, 128, 255));

    char buf[32];
    /* HP bar */
    rect(118.0f, 5.0f, 86.0f, 12.0f, rgba(12, 12, 20, 255));
    for (int i = 0; i < g_playerHp; ++i) {
        rect(120.0f + i * 14.0f, 7.0f, 12.0f, 8.0f, rgba(226, 58, 72, 255));
    }

    /* Coins counter */
    int coins = g_coinCount;
    int idx = 0;
    int tmp = coins;
    if (tmp == 0) buf[idx++] = '0';
    while (tmp > 0 && idx < 10) { buf[idx++] = (char)('0' + (tmp % 10)); tmp /= 10; }
    for (int i = 0; i < idx / 2; ++i) { char t = buf[i]; buf[i] = buf[idx - 1 - i]; buf[idx - 1 - i] = t; }
    buf[idx] = 0;
    rect(228.0f, 5.0f, 10.0f, 10.0f, rgba(255, 204, 48, 255));
    drawText(242.0f, 5.0f, buf, 1.0f, rgba(255, 232, 160, 255));

    /* Controls hint */
    drawText(320.0f, 5.0f, "X: ATTACK", 1.0f, rgba(160, 190, 230, 255));

    /* FPS */
    int fps = (int)(1.0f / 0.0166667f + 0.5f);
    int fi = 0;
    buf[fi++] = 'F'; buf[fi++] = 'P'; buf[fi++] = 'S'; buf[fi++] = ':';
    tmp = fps;
    char rev[8]; int ri = 0;
    while (tmp > 0) { rev[ri++] = (char)('0' + (tmp % 10)); tmp /= 10; }
    while (ri > 0) buf[fi++] = rev[--ri];
    buf[fi] = 0;
    drawText(8.0f, SCR_H - 14.0f, buf, 1.0f, rgba(120, 150, 180, 200));
}

static void initGu() {
    sceGuInit();
    sceGuStart(GU_DIRECT, g_displayList);
    sceGuDrawBuffer(GU_PSM_8888, (void *)0, 512);
    sceGuDispBuffer(SCR_W, SCR_H, (void *)0x88000, 512);
    sceGuDepthBuffer((void *)0x110000, 512);
    sceGuOffset(2048 - SCR_W / 2, 2048 - SCR_H / 2);
    sceGuViewport(2048, 2048, SCR_W, SCR_H);
    sceGuScissor(0, 0, SCR_W, SCR_H);
    sceGuEnable(GU_SCISSOR_TEST);
    sceGuDisable(GU_DEPTH_TEST);
    sceGuDisable(GU_CULL_FACE);
    sceGuShadeModel(GU_FLAT);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuEnable(GU_BLEND);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(1);
}

int main() {
    setupCallbacks();
    scePowerSetClockFrequency(333, 333, 166);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    initGu();
    initGame();

    SceCtrlData pad;
    unsigned long long lastTime = sceKernelGetSystemTimeWide();
    float accumulator = 0.0f;
    const float fixedStep = 1.0f / 60.0f;

    while (true) {
        sceCtrlReadBufferPositive(&pad, 1);

        unsigned long long now = sceKernelGetSystemTimeWide();
        float dt = (float)(now - lastTime) / 1000000.0f;
        lastTime = now;
        if (dt > 0.1f) dt = 0.1f;
        accumulator += dt;

        int steps = 0;
        while (accumulator >= fixedStep && steps < 4) {
            updateGame(fixedStep, pad);
            accumulator -= fixedStep;
            steps++;
        }
        if (steps == 4) accumulator = 0.0f;

        sceGuStart(GU_DIRECT, g_displayList);
        sceGuClearColor(rgba(8, 10, 18, 255));
        sceGuClear(GU_COLOR_BUFFER_BIT);
        renderGame();
        flushSprites();
        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();
    return 0;
}
