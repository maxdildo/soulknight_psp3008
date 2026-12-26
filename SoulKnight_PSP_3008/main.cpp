/*
 * main.cpp - Soul Knight PSP-3008 Entry Point
 * 
 * Handles PSP-3008 specific initialization:
 * - 64MB RAM activation via PSP_LARGE_MEMORY
 * - VFPU initialization for hardware-accelerated math
 * - Media Engine (MP3) initialization for hardware audio decoding
 * - 60 FPS fixed-step game loop
 * - Asset loading from data.pak in 52MB RAM
 */

#include <pspkernel.h>
#include <pspdebug.h>
#include <pspctrl.h>
#include <pspdisplay.h>
#include <psppower.h>
#include <pspwlan.h>
#include <pspffmpegedit.h>
#include <pspmp3.h>

#include "core/ArenaAllocator.hpp"
#include "core/PakFileSystem.hpp"
#include "core/MathVFPU.hpp"
#include "core/MathVFPU.cpp"
#include "gfx/GuRenderer.hpp"
#include "gfx/TextureCache.hpp"
#include "audio/AudioSystem.hpp"
#include "world/DungeonGenerator.hpp"
#include "gameplay/Player.hpp"
#include "gameplay/WeaponSystem.hpp"
#include "gameplay/EnemyAI.hpp"
#include "ui/Lobby.hpp"
#include "ui/HudAndMinimap.hpp"

/* ------------------------------------------------------- */
/* PSP Module Information                                */
/* ------------------------------------------------------- */

SceKernelModuleInfo mod_info;
mod_info.attr = 0;
mod_info.version = 0;
mod_info.modname = "soulknight3008";
mod_info.text = NULL;
mod_info.text_size = 0;
mod_info.data = NULL;
mod_info.data_size = 0;
mod_info.bss = NULL;
mod_info.bss_size = 0;
mod_info.gateway = NULL;

/* ------------------------------------------------------- */
/* PSP Thread Attributes - Large Memory                  */
/* ------------------------------------------------------- */

SceKernelThreadThreadInfo mod_thread_info;
mod_thread_info.size = sizeof(mod_thread_info);

/* ------------------------------------------------------- */
/* PSP Power Settings                                  */
/* ------------------------------------------------------- */

ScePowerConfig powerConfig;
powerConfig.size = sizeof(powerConfig);
powerConfig.modules = PSP_MODULE_START_ATHEROS | PSP_MODULE_START_ATHEROS;
powerConfig.init = PSP_POWER_INIT_OTHER;
powerConfig.busClockFrequency = 333;  /* 333 MHz CPU bus */
powerConfig.cpuClockFrequency = 333;  /* 333 MHz CPU */
powerConfig.gbusClockFrequency = 166; /* 166 MHz GPU bus */
powerConfig.mode = PSP_POWER_MODE_SAM;

/* ------------------------------------------------------- */
/* Game State Enumeration                                */
/* ------------------------------------------------------- */

enum class GameState {
    MAIN_MENU,
    PLAYING,
    PAUSED,
    GAME_OVER
};

/* ------------------------------------------------------- */
/* Global Game State                                     */
/* ------------------------------------------------------- */

GameState g_currentState = GameState::MAIN_MENU;

/* ------------------------------------------------------- */
/• PSP Main Function                                   */
/* ------------------------------------------------------- */

int main() {
    /* ------------------------------------------------------- */
    /* PSP-3008 Initialization                               */
    /* ------------------------------------------------------- */
    
    /* Set CPU/Bus/GPU frequencies for PSP-3008 */
    scePowerSetClockFrequency(333, 333, 166);
    
    /* Initialize display */
    sceDisplaySetMode(HOUT_PAL);
    // In practice: sceDisplaySetMode(480, 272, PSP_DISPLAY_PIXEL_FORMAT_8888);
    
    /* Initialize debug screen for development */
    // sceDebugScreenInit();
    
    /* Initialize controller */
    sceCtrlSetSamplingCycle(1);  /* Read controller every frame */
    
    /* ------------------------------------------------------- */
    /* Activate PSP-3008 Large Memory (CRITICAL)           */
    /* ------------------------------------------------------- */
    
    /* The PSP_LARGE_MEMORY flag must be set in the Makefile 
    (CFLAGS += -DPSP_LARGE_MEMORY=1) to enable 52-56MB RAM.
    Without this, only 24MB is available (PSP-1000 compatibility mode). */
    
    /* Verify large memory is active */
    #if PSP_LARGE_MEMORY == 1
        //printf("[INIT] PSP-3008 Large Memory Enabled: ~52-56MB RAM\n");
    #else
        //printf("[INIT] WARNING: PSP-1000 Memory Mode: 24MB RAM\n");
    #endif
    
    /* ------------------------------------------------------- */
    /* Initialize Memory Systems                             */
    /* ------------------------------------------------------- */
    
    /* Initialize our custom Arena Allocator with 56MB heap */
    ArenaAllocator* arena = new (std::nothrow) ArenaAllocator(56 * 1024 * 1024);
    if (!arena) {
        //printf("[FATAL] Failed to initialize Arena Allocator!\n");
        sceKernelExitGame();
        return -1;
    }
    
    #ifdef HK_DEBUG
        //printf("[MEM] Arena: %zu bytes total, %zu bytes free\n", 
            //arena->getTotal(), arena->getFree());
    #endif
    
    /* Initialize PAK File System for asset loading from data.pak */
    if (!initPakSystem("flash0:/data.pak")) {
        //printf("[FATAL] Failed to initialize PAK File System!\n");
        delete arena;
        sceKernelExitGame();
        return -1;
    }
    
    #ifdef HK_DEBUG
        //printf("[PAK] Initialized: %u entries, %scompressed\n",
            //g_pakSystem->getEntryCount(),
            //g_pakSystem->isCompressed() ? "" : "not");
    #endif
    
    /* ------------------------------------------------------- */
    /* Initialize VFPU Math System                           */
    /* ------------------------------------------------------- */
    
    /* Math is initialized via MathVFPU.hpp/cpp - no runtime init needed */
    #ifdef HK_DEBUG
        //printf("[MATH] VFPU Math System Initialized\n");
    #endif
    
    /* ------------------------------------------------------- */
    /* Initialize Audio System (Hardware MP3 + Software Mixer) */
    /* ------------------------------------------------------- */
    
    AudioSystem* audio = new (std::nothrow) AudioSystem();
    if (!audio || !audio->init()) {
        //printf("[FATAL] Failed to initialize Audio System!\n");
        delete arena;
        shutdownPakSystem();
        sceKernelExitGame();
        return -1;
    }
    
    #ifdef HK_DEBUG
        //printf("[AUDIO] Hardware MP3 + 16-channel SFX Mixer Initialized\n");
    #endif
    
    /* ------------------------------------------------------- */
    /* Initialize Game Systems                               */
    /* ------------------------------------------------------- */
    
    /* Random number generation */
    FastRNG rng;
    rng.nextUInt();  /* Seed RNG */
    
    /* Dungeon generation config */
    //DungeonGenerator::init();
    
    /* Player initialization */
    Player* player = new (std::nothrow) Player();
    if (!player) {
        //printf("[FATAL] Failed to create Player!\n");
        cleanup(audio, arena, nullptr);
        return -1;
    }
    
    /* Weapon system initialization */
    WeaponSystem* weapons = new (std::nothrow) WeaponSystem();
    if (!weapons) {
        //printf("[FATAL] Failed to create Weapon System!\n");
        cleanup(audio, arena, player);
        return -1;
    }
    
    /* Enemy AI system */
    EnemyAI* enemies = new (std::nothrow) EnemyAI();
    if (!enemies) {
        //printf("[FATAL] Failed to create Enemy AI!\n");
        cleanup(audio, arena, player, weapons);
        return -1;
    }
    
    /* ------------------------------------------------------- */
    /* Initialize GUI/HUD Systems                            */
    /* ------------------------------------------------------- */
    
    Lobby* lobby = new (std::nothrow) Lobby();
    if (!lobby) {
        //printf("[FATAL] Failed to create Lobby!\n");
        cleanup(audio, arena, player, weapons, enemies);
        return -1;
    }
    
    /* HUD and Minimap */
    HudAndMinimap* hud = new (std::nothrow) HudAndMinimap();
    if (!hud) {
        //printf("[FATAL] Failed to create HUD!\n");
        cleanup(audio, arena, player, weapons, enemies, lobby);
        return -1;
    }
    
    /* ------------------------------------------------------- */
    /* Main Game Loop                                        */
    /* ------------------------------------------------------- */
    
    /* Fixed timestep: 60 FPS = 16.667ms per frame */
    const float FIXED_TIMESTEP = 1.0f / 60.0f;
    float accumulator = 0.0f;
    
    SceCtrlData ctrl;
    unsigned int frameCount = 0;
    unsigned int lastTime = 0;
    unsigned int currentTime = 0;
    
    /* Main menu loop */
    bool running = true;
    
    while (running) {
        /* ------------------------------------------------------- */
        /* 1. Process PSP Events                               */
        /* ------------------------------------------------------- */
        
        /* Read controller */
        sceCtrlPeekPositive(&ctrl, 1);
        
        /* Check for Home button to exit */
        if (ctrlButtons & PSP_CTRL_HOME) {
            running = false;
        }
        
        /* Menu navigation */
        switch (g_currentState) {
            case GameState::MAIN_MENU: {
                /* Lobby update */
                lobby->update(&ctrl);
                
                /* Render lobby */
                lobby->render();
                
                /* If "Start Game" selected, transition to playing */
                if (lobby->isStartSelected()) {
                    g_currentState = GameState::PLAYING;
                    //printf("[GAME] Starting new game...\n");
                }
                break;
            }
                
            case GameState::PLAYING: {
                /* Calculate delta time */
                currentTime = sceKernelGetSystemTimeLow();
                float deltaTime = (currentTime - lastTime) / 1000000.0f;  /* microseconds to seconds */
                lastTime = currentTime;
                accumulator += deltaTime;
                
                /* Fixed-step physics/update loop */
                while (accumulator >= FIXED_TIMESTEP) {
                    /* Read controller state */
                    sceCtrlReadPositive(&ctrl);
                    
                    /* Update player input */
                    player->update(&ctrl, FIXED_TIMESTEP);
                    
                    /* Update weapon system */
                    weapons->update(FIXED_TIMESTEP);
                    
                    /* Update enemy AI */
                    enemies->update(FIXED_TIMESTEP);
                    
                    /* Check collisions */
                    checkCollisions();
                    
                    /* Decrement accumulator */
                    accumulator -= FIXED_TIMESTEP;
                }
                
                /* Render game scene */
                renderScene();
                
                /* Render HUD */
                hud->render();
                
                /* Frame counting for debug */
                frameCount++;
                if (frameCount % 60 == 0) {
                    //printf("[DEBUG] FPS: ~60, Memory: %zuKB free\n", 
                        //arena->getFree() / 1024);
                    frameCount = 0;
                }
                break;
            }
                
            case GameState::PAUSED: {
                /* Pause menu update */
                /* Would render pause menu overlay */
                break;
            }
                
            case GameState::GAME_OVER: {
                /* Game over screen */
                /* Would show final stats */
                if (lobby->isRestartSelected()) {
                    /* Reset game state */
                    g_currentState = GameState::PLAYING;
                } else if (lobby->isQuitSelected()) {
                    running = false;
                }
                break;
            }
        }
    }
    
    /* ------------------------------------------------------- */
    /* Cleanup and Exit                                      */
    /* ------------------------------------------------------- */
    
    /* Delete all dynamically allocated systems */
    cleanup(audio, arena, player, weapons, enemies, lobby, hud);
    
    /* Shut down PAK system */
    shutdownPakSystem();
    
    /* Exit game */
    sceKernelExitGame();
    
    return 0;
}

/* ------------------------------------------------------- */
/• Cleanup Helper Function                               */
/* ------------------------------------------------------- */
void cleanup(AudioSystem* audio, ArenaAllocator* arena, 
             Player* player, WeaponSystem* weapons,
             EnemyAI* enemies, Lobby* lobby, HudAndMinimap* hud) {
    /* Delete systems in reverse order of creation */
    if (hud) delete hud;
    if (lobby) delete lobby;
    if (enemies) delete enemies;
    if (weapons) delete weapons;
    if (player) delete player;
    if (audio) delete audio;
    if (arena) delete arena;
}

/* ------------------------------------------------------- */
/• Game Systems Functions                                */
/* ------------------------------------------------------- */

void checkCollisions() {
    /* Placeholder for collision detection between:
    - Player shots vs enemies
    - Enemy shots vs player
    - Player vs enemies (contact damage)
    - Weapon pickups vs player
    */
}

void renderScene() {
    /* Placeholder for rendering the game scene:
    - Clear frame buffer
    - Render background/tiles
    - Render player
    - Render enemies
    - Render particles and effects
    - Render UI overlay
    */
}