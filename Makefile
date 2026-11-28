OO := $(OO_PS4_TOOLCHAIN)
SDK := /opt/GoldHEN_Plugins_SDK

TARGET := build/MyModMenu.prx
OELF := build/MyModMenu.oelf

CC := clang++
LD := ld.lld
FSELF := $(shell find $(OO) -name "create-fself" | head -n 1)

CFLAGS := --target=x86_64-pc-freebsd12-elf -fPIC -funwind-tables \
          -I$(OO)/include -I$(OO)/include/c++v1 -I$(SDK)/include

LDFLAGS := -m elf_x86_64 -pie --script $(OO)/link.x --eh-frame-hdr --entry=_init \
           -L$(OO)/lib -L$(SDK) \
           $(SDK)/build/crtprx.o \
           -lkernel -lc -lc++ -lScePad -lSceUserService -lGoldHEN_Hook

all: $(TARGET)

$(TARGET): src/main.cpp
	mkdir -p build
	$(CC) $(CFLAGS) -c src/main.cpp -o build/main.o
	$(LD) $(LDFLAGS) build/main.o -o $(OELF)
	$(FSELF) -in=$(OELF) -out=$(TARGET) --lib=$(TARGET) --paid 0x3800000000000011
	ls -lh $(TARGET)
	test -s $(TARGET)
