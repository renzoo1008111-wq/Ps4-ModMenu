OO := $(OO_PS4_TOOLCHAIN)
SDK := /opt/GoldHEN_Plugins_SDK

TARGET := build/MyModMenu.prx
SOFILE := build/MyModMenu.so
STUB := build/MyModMenu_Stub.so

CC := clang++
LD := ld.lld
FSELF := $(shell find $(OO) -name "create-fself" | head -n 1)

CFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables \
          -I$(OO)/include -I$(OO)/include/c++v1 -I$(SDK)/include

LDFLAGS := -m elf_x86_64 -shared --script $(OO)/link.x --eh-frame-hdr \
           -L$(OO)/lib -L$(SDK) \
           $(SDK)/build/crtprx.o \
           -lkernel -lc -lc++ -lScePad -lSceUserService -lGoldHEN_Hook

all: $(TARGET)

$(TARGET): src/main.cpp
	mkdir -p build
	$(CC) $(CFLAGS) -c src/main.cpp -o build/main.o
	$(LD) $(LDFLAGS) build/main.o -o $(SOFILE)
	$(FSELF) -in=$(SOFILE) -out=$(TARGET) --lib=$(STUB) --paid 0x3800000000000011
	ls -lh $(TARGET)
	test -s $(TARGET)
