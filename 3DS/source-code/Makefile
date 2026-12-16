include /home/claude/tc/env.mk
TCT := /home/claude/tc
B2 := $(TCT)/box2d
CXXF := $(CF) -O3 -ffast-math -fno-rtti -fno-exceptions -fno-threadsafe-statics -std=gnu++17 -I$(B2)/include -I$(B2)/src -Isrc -Ibuild -Wall -Wno-unused-variable -Wno-missing-braces -Wno-class-memaccess -Wno-misleading-indentation -Wno-unused-value -Wno-unused-but-set-variable
SRC := $(wildcard src/*.cpp)
IMGC := adler32 crc32 inffast inflate inftrees zutil infback
IMGO := $(addprefix build/img_,$(addsuffix .o,$(IMGC))) build/img_JPEGDEC.o build/img_PNGdec.o
IMGF := -D__MCUXPRESSO -DPNG_MAX_BUFFERED_PIXELS=33000 -Isrc/img
B2S := $(shell find $(B2)/src/collision $(B2)/src/common $(B2)/src/dynamics -name '*.cpp')
OBJ := $(patsubst src/%.cpp,build/%.o,$(SRC)) $(patsubst $(B2)/src/%.cpp,build/b2/%.o,$(B2S)) $(IMGO) build/crt0.o
LIBS := $(TCT)/out/lib/libcitro3d.a $(TCT)/out/lib/libctru.a
all: build/game.elf
build/shader_shbin.h: src/shader.v.pica
	@mkdir -p build
	$(TCT)/picasso/picasso -o build/shader.shbin $<
	cd build && $(TCT)/general-tools/bin2s -H shader_shbin.h shader.shbin > shader.s && sed -i 's/shader_shbin/shader_shbin/' shader.s && $(CC) $(ARCH) -c shader.s -o shader.o
build/%.o: src/%.cpp build/shader_shbin.h $(wildcard src/*.h) $(wildcard src/*.inl) $(wildcard src/gen/*.inc)
	$(CXX) $(CXXF) -c $< -o $@
build/img_%.o: src/img/%.c
	$(CC) $(CF) -O2 $(IMGF) -w -c $< -o $@
build/img_%.o: src/img/%.cpp
	$(CXX) $(CXXF) $(IMGF) -w -c $< -o $@
build/photo.o: CXXF += $(IMGF)
build/b2/%.o: $(B2)/src/%.cpp
	@mkdir -p $(dir $@)
	$(CXX) $(CXXF) -w -c $< -o $@
build/crt0.o: $(TCT)/devkitarm-crtls/3dsx_crt0.s
	$(CC) $(ARCH) -c $< -o $@
build/game.elf: $(OBJ) $(LIBS)
	$(CXX) $(ARCH) -nostdlib -T $(TCT)/devkitarm-crtls/3dsx.ld -Wl,-d -Wl,--emit-relocs -Wl,--use-blx -Wl,--gc-sections -Wl,-Map,build/game.map -L$(NL)/lib -o $@ build/crt0.o $(shell $(CC) $(ARCH) -print-file-name=crti.o) $(shell $(CC) $(ARCH) -print-file-name=crtbegin.o) $(filter-out build/crt0.o,$(OBJ)) build/shader.o -Wl,--start-group $(LIBS) -lsupc++ -lc -lsysbase -lm -lgcc -Wl,--end-group $(shell $(CC) $(ARCH) -print-file-name=crtend.o) $(shell $(CC) $(ARCH) -print-file-name=crtn.o)
