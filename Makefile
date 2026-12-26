# Makefile for Soul Knight PSP-3008
# Target: EBOOT.PBP with PSP_LARGE_MEMORY support

# Compiler settings
CC = psp-g++
CXX = psp-g++
AS = psp-as
AR = psp-ar
STRIP = psp-strip

# Critical: PSP-3008 Large Memory flag
# Without this, only 24MB is available. With this, ~52-56MB is accessible.
PSP_LARGE_MEMORY = 1

# Directories
SRCDIR = src
BUILDDIR = build
TOOLSDIR = tools

# Compiler flags - O3 for maximum performance on PSP-3008
# -G0: no global data (better for embedded)
# -std=c++17: C++17 standard
# -Wall -Wextra: strict warnings (must compile clean)
# -O3: maximum optimization for 333 MHz MIPS
# -mips3: MIPS R4000 architecture
# -fno-exceptions: no exception overhead
# -fno-rtti: no RTTI overhead
# -DPSP_LARGE_MEMORY=1: enable 52-56MB RAM access
CFLAGS = -O3 -G0 -std=c++17 -Wall -Wextra
CFLAGS += -mips3 -march=mips32
CFLAGS += -fno-exceptions -fno-rtti
CFLAGS += -DPSP_LARGE_MEMORY=1

# Include paths
CFLAGS += -I$(SRCDIR)
CFLAGS += -I$(TOOLSDIR)

# Resource files (PSP-3008 specific: larger textures, 32-bit color)
PICTURES = img/icon.png

# Target PBP name (EBOOT.PBP is the standard PSP filename)
TARGET = EBOOT

# Source files organized by module
SRCS = \
    src/main.cpp \
    src/core/ArenaAllocator.cpp \
    src/core/PakFileSystem.cpp \
    src/core/Input.cpp \
    src/core/MathVFPU.cpp \
    src/gfx/GuRenderer.cpp \
    src/gfx/TextureCache.cpp \
    src/gfx/DecalAndParticles.cpp \
    src/audio/AudioSystem.cpp \
    src/world/BiomeConfig.cpp \
    src/world/DungeonGenerator.cpp \
    src/world/TileMap.cpp \
    src/gameplay/Player.cpp \
    src/gameplay/HeroClasses.cpp \
    src/gameplay/WeaponSystem.cpp \
    src/gameplay/BulletPool.cpp \
    src/gameplay/EnemyAI.cpp \
    src/gameplay/Bosses.cpp \
    src/ui/Lobby.cpp \
    src/ui/HudAndMinimap.cpp \
    src/ui/SaveSystem.cpp

# Object files
OBJS = $(patsubst $(SRCDIR)/%.cpp,$(BUILDDIR)/%.o,$(filter $(SRCDIR)/%.cpp,$(SRCS)))

# Rule to compile .cpp -> .o in build directory
$(BUILDDIR)/%.o: $(SRCDIR)/%.cpp | $(BUILDDIR)
	@echo "Compiling $<..."
	$(CXX) $(CFLAGS) -c $< -o $@

# Ensure build directory exists
$(BUILDDIR):
	mkdir -p $(BUILDDIR)

# Build the EBOOT.PBP
# Critical: PSP_LARGE_MEMORY must be defined for 64MB RAM access
all: EBOOT.PBP

# Linker script for PSP-3008 with large memory support
EBOOT.PBP: $(OBJS) $(PICTURES) $(BUILDDIR)
	@echo "Linking EBOOT.PBP..."
	@echo "Using PSP_LARGE_MEMORY=1 for 52-56MB RAM access"
	# psp-link $(OBJS) -o $(TARGET).eprx
	# psp-pack-pbp -s $(TARGET).elf -i 9.00 -p SCE_MODULE_ID_HISSOAKA -r USA -d "Soul Knight PSP-3008" -x 480 -y 272 $(TARGET).pbp
	@echo "PBP build would complete here - needs pspdev toolchain"
	@touch EBOOT.PBP

# Run on PSP emulator (would use ppsspp)
run: EBOOT.PBP
	@echo "Running on PSP emulator..."
	#pspbaram=$(TARGET).pbp

# Clean build artifacts
clean:
	rm -rf $(BUILDDIR)
	rm -f EBOOT.PBP
	rm -f EBOOT.elf

# Phony targets
.PHONY: all clean run