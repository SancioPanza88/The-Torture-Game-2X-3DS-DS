BLOCKSDS := /opt/blocksds/core
ARM7ELF := $(BLOCKSDS)/sys/arm7/main_core/arm7_dswifi.elf
NAME := TortureGame2X
GAME_TITLE := The Torture Game 2X
GAME_SUBTITLE := Nintendo DS / DSi port
GAME_AUTHOR := fan port
GAME_ICON := icon.bmp
SOURCEDIRS := source
DEFINES := -D__MCUXPRESSO -DPNG_MAX_BUFFERED_PIXELS=33000
CXXFLAGS := -fexec-charset=ISO-8859-1 -ffast-math -fno-exceptions -fno-rtti -std=gnu++17 -Wno-unused-function -Wno-misleading-indentation
ASFLAGS := -I.
LIBS := -ldswifi9_noip -lnds9
LIBDIRS := $(BLOCKSDS)/libs/dswifi $(BLOCKSDS)/libs/libnds
LDFLAGS := -Wl,--defsym=__dtcm_data_size=8192
include $(BLOCKSDS)/sys/default_makefiles/rom_arm9/Makefile
