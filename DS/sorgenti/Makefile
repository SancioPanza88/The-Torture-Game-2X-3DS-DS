BLOCKSDS := /opt/blocksds/core
ARM7ELF := $(BLOCKSDS)/sys/arm7/main_core/arm7_minimal.elf
NAME := TortureGame2X
GAME_TITLE := The Torture Game 2X
GAME_SUBTITLE := Nintendo DS / DSi port
GAME_AUTHOR := fan port
GAME_ICON := icon.bmp
SOURCEDIRS := source
CXXFLAGS := -fexec-charset=ISO-8859-1 -ffast-math -fno-exceptions -fno-rtti -std=gnu++17 -Wno-unused-function -Wno-misleading-indentation
ASFLAGS := -I.
LDFLAGS := -Wl,--defsym=__dtcm_data_size=8192
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
