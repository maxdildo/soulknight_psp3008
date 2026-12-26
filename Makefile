# Makefile for Soul Knight PSP-3008 - uses PSPSDK build system
# Target: EBOOT.PBP with PSP_LARGE_MEMORY support

# PSP settings
TARGET = soulknight
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Soul Knight PSP
PSP_EBOOT_ICON = ICON0.PNG
PSP_EBOOT_PIC1 = PIC1.PNG

# SDK path
PSPSDK=$(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak

# PSP-3008 Large Memory flag
# Override default if needed - add to CFLAGS
CFLAGS += -DPSP_LARGE_MEMORY=1

# Additional source files from src/ directory
# The PSPSDK build.mak handles compilation of files in $(PSP_SRC_DIR)
# We specify our source directory
PSP_SRC_DIR = src

# Include paths for our source code
CFLAGS += -I$(SRCDIR)