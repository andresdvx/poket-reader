.DEFAULT_GOAL := all

ifeq ($(strip $(DEVKITARM)),)
$(error Set DEVKITARM or open the devkitPro MSYS2 shell)
endif

APP_TITLE := Poket Reader
APP_DESCRIPTION := Your library in your pocket.
APP_AUTHOR := Poket Reader contributors
include $(DEVKITARM)/3ds_rules

ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CPPFLAGS := -D__3DS__ -I$(CTRULIB)/include
CXXFLAGS := $(ARCH) -std=c++17 -O2 -g -Wall -Wextra -mword-relocations -ffunction-sections
LDFLAGS := $(ARCH) -specs=3dsx.specs -g
LIBPATHS := -L$(CTRULIB)/lib
LIBS := -lctru -lm
LD := $(CXX)

ifeq ($(BUILDING),)

.PHONY: all clean

all: build
	@$(MAKE) --no-print-directory -C build -f ../Makefile BUILDING=1

build:
	@mkdir -p $@

clean:
	@rm -rf build
	@rm -f poket-reader.3dsx poket-reader.elf poket-reader.smdh

else

VPATH := ../source
DEPSDIR := .
OFILES := main.o
_3DSXFLAGS := --smdh=../poket-reader.smdh

.PHONY: all

all: ../poket-reader.3dsx

../poket-reader.3dsx: ../poket-reader.elf ../poket-reader.smdh
../poket-reader.elf: $(OFILES) ../Makefile
main.o: ../Makefile

-include main.d

endif
