/*
 * main.cpp - Soul Knight PSP-3008
 *
 * Full pixel-art roguelike prototype for the Sony PSP (480x272, 60 FPS).
 * Single translation unit: all game systems live in the game/ include
 * folder and are compiled together below in dependency order.
 */

#include <pspkernel.h>
#include <pspdisplay.h>
#include <pspctrl.h>
#include <pspgu.h>
#include <pspgum.h>
#include <psppower.h>
#include <pspaudio.h>
#include <pspaudiolib.h>

#include <math.h>
#include <string.h>
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

PSP_MODULE_INFO("SoulKnightPSP", 0, 1, 0);
PSP_MAIN_THREAD_ATTR(THREAD_ATTR_USER | THREAD_ATTR_VFPU);
PSP_HEAP_SIZE_KB(-2048);

#define SCR_W 480
#define SCR_H 272

/* ------------------------------------------------------------------ */
/* Game systems (order matters: gfx -> audio -> world -> gameplay ->   */
/* rendering -> HUD/menus)                                             */
/* ------------------------------------------------------------------ */
#include "game/gfx_base.inc"
#include "game/gfx_art.inc"
#include "game/gfx_chars.inc"
#include "game/audio.inc"
#include "game/world.inc"
#include "game/gameplay_core.inc"
#include "game/gameplay_ai.inc"
#include "game/render.inc"
#include "game/render_hud.inc"

/* ------------------------------------------------------------------ */
/* GU display list + init                                              */
/* ------------------------------------------------------------------ */
static unsigned int __attribute__((aligned(16))) g_displayList[65536];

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
    sceGuDisable(GU_LIGHTING);
    sceGuShadeModel(GU_FLAT);
    sceGuBlendFunc(GU_ADD, GU_SRC_ALPHA, GU_ONE_MINUS_SRC_ALPHA, 0, 0);
    sceGuEnable(GU_BLEND);
    sceGuEnable(GU_TEXTURE_2D);
    sceGuFinish();
    sceGuSync(0, 0);
    sceDisplayWaitVblankStart();
    sceGuDisplay(1);
}

static void bindAtlas() {
    sceGuTexMode(GU_PSM_8888, 0, 0, 0);
    sceGuTexImage(0, ATLAS_SIZE, ATLAS_SIZE, ATLAS_SIZE, g_atlas);
    sceGuTexFunc(GU_TFX_MODULATE, GU_TCC_RGBA);
    sceGuTexFilter(GU_NEAREST, GU_NEAREST);
    sceGuTexWrap(GU_CLAMP, GU_CLAMP);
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
/* Game loop logic                                                     */
/* ------------------------------------------------------------------ */
static void updateGame(float dt, const SceCtrlData &pad) {
    g_worldTime += dt;
    updatePlayer(dt, pad);
    updateRooms(dt);
    updateEnemies(dt);
    updateBullets(dt);
    updatePickups(dt);
    updateChests(dt);
    updateBreakables(dt);
    updateParticles(dt);
    updateBeams(dt);
    updateCamera(dt);
}

static void updateMenu(float dt, const SceCtrlData &pad) {
    g_menuTime += dt;
    uint32_t pressed = pad.Buttons & ~g_menuPrevButtons;
    g_menuPrevButtons = pad.Buttons;
    if (pressed & (PSP_CTRL_LEFT | PSP_CTRL_RIGHT)) {
        g_menuSel ^= 1;
        sfxTrigger(SFX_PICKUP);
    }
    if (pressed & (PSP_CTRL_CROSS | PSP_CTRL_START)) {
        startRun(g_menuSel);
        g_prevButtons = pad.Buttons;
        g_menuTime = 0.0f;
        g_mode = 1;
        sfxTrigger(SFX_WAVE);
    }
}

static void updatePlay(float dt, const SceCtrlData &pad) {
    g_menuTime += dt;
    if (g_gameOver) {
        g_worldTime += dt;
        updateParticles(dt);
        updateBeams(dt);
        if (g_shake > 0.0f) {
            g_shake -= dt;
            if (g_shake < 0.0f) g_shake = 0.0f;
        }
        uint32_t pressed = pad.Buttons & ~g_prevButtons;
        g_prevButtons = pad.Buttons;
        if (pressed & PSP_CTRL_CROSS) {
            int ch = g_player.character;
            startRun(ch);
            g_prevButtons = pad.Buttons;
            g_menuTime = 0.0f;
        } else if (pressed & PSP_CTRL_SELECT) {
            g_mode = 0;
            g_menuSel = g_player.character;
            g_menuPrevButtons = pad.Buttons;
            g_menuTime = 0.0f;
        }
        return;
    }
    updateGame(dt, pad);
}

int main() {
    setupCallbacks();
    scePowerSetClockFrequency(333, 333, 166);
    sceCtrlSetSamplingCycle(0);
    sceCtrlSetSamplingMode(PSP_CTRL_MODE_ANALOG);

    generateAtlas();
    initAudio();
    initGu();

    SceCtrlData pad;
    memset(&pad, 0, sizeof(pad));
    pad.Lx = 128;
    pad.Ly = 128;
    g_player.character = 0;

    unsigned long long lastTime = sceKernelGetSystemTimeWide();
    float accumulator = 0.0f;
    const float fixedStep = 1.0f / 60.0f;

    while (true) {
        sceCtrlReadBufferPositive(&pad, 1);

        unsigned long long now = sceKernelGetSystemTimeWide();
        float dt = (float)(now - lastTime) / 1000000.0f;
        lastTime = now;
        if (dt > 0.1f) dt = 0.1f;
        if (dt < 0.0f) dt = 0.0f;
        accumulator += dt;

        int steps = 0;
        while (accumulator >= fixedStep && steps < 4) {
            if (g_mode == 0) updateMenu(fixedStep, pad);
            else updatePlay(fixedStep, pad);
            accumulator -= fixedStep;
            steps++;
        }
        if (steps == 4) accumulator = 0.0f;

        sceGuStart(GU_DIRECT, g_displayList);
        beginVertexBatch();
        sceGuClearColor(hexColor(0x05060C));
        sceGuClear(GU_COLOR_BUFFER_BIT);
        bindAtlas();

        if (g_mode == 0) {
            renderTitle(g_menuSel, g_menuTime);
        } else {
            renderWorld();
            renderHUD();
            if (g_gameOver) renderGameOver();
        }

        flushBatch();
        sceGuFinish();
        sceGuSync(0, 0);
        sceDisplayWaitVblankStart();
        sceGuSwapBuffers();
    }

    sceGuTerm();
    return 0;
}
