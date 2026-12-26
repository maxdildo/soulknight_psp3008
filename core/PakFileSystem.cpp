/*
 * core/PakFileSystem.cpp - PSP-3008 PAK File System Implementation
 * 
 * Manages the data.pak archive containing all game assets.
 * Loads from 52MB RAM with zero latency (vs Memory Stick).
 */

#include "PakFileSystem.hpp"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <cstring>

// Define SIZE_MAX if not defined
#ifndef SIZE_MAX
    #define SIZE_MAX (~0u)
#endif

// Define the global pointer
PakFileSystem* g_pakSystem = nullptr;

/* ------------------------------------------------------- */
/* Initialize the global PAK system                      */
bool initPakSystem(const std::string& pakPath) {
    /* Delete existing if any */
    if (g_pakSystem) {
        shutdownPakSystem();
    }
    
    /* Create new instance */
    g_pakSystem = new (std::nothrow) PakFileSystem(pakPath);
    return g_pakSystem && g_pakSystem->isValid();
}

/* ------------------------------------------------------- */
/* Shut down the global PAK system                     */
void shutdownPakSystem() {
    if (g_pakSystem) {
        g_pakSystem->close();
        delete g_pakSystem;
        g_pakSystem = nullptr;
    }
}

/* ------------------------------------------------------- */
/* Convenience: read file from PAK                      */
bool readPakFile(const std::string& filename, std::vector<uint8_t>& outData) {
    if (!g_pakSystem) return false;
    return g_pakSystem->read(filename, outData);
}

/* ------------------------------------------------------- */
/* PSP-3008 Main function integration                  */
/* In main.cpp, call: initPakSystem("flash0:/data.pak"); */

#endif /* _PSP_PAK_FILE_SYSTEM_CPP */