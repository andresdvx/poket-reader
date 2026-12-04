.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

ifeq ($(strip $(DEVKITARM)),)
$(error Set DEVKITARM or open the devkitPro MSYS2 shell)
endif

APP_TITLE := Poket Reader
VERSION_FILE := $(if $(BUILDING),../)VERSION
APP_VERSION := $(strip $(file <$(VERSION_FILE)))
APP_DESCRIPTION := Your library in your pocket. Version $(APP_VERSION)
APP_AUTHOR := @andressdvx
include $(DEVKITARM)/3ds_rules

ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CPPFLAGS := -D__3DS__ -DPOKET_VERSION='"$(APP_VERSION)"' -DPUGIXML_NO_XPATH -I../include -I../vendor/pugixml -I../vendor/stb -I$(CTRULIB)/include -I$(PORTLIBS)/include
CXXFLAGS := $(ARCH) -std=c++17 -O2 -g -Wall -Wextra -mword-relocations -ffunction-sections
LDFLAGS := $(ARCH) -specs=3dsx.specs -g
LIBPATHS := -L$(CTRULIB)/lib -L$(PORTLIBS)/lib
LIBS := -lcitro2d -lcitro3d -lctru -lminizip -lz -lm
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

VPATH := ../source ../source/core/application ../source/core/filesystem ../source/core/input ../source/core/logging ../source/ui ../source/epub ../source/reader ../source/library ../vendor/pugixml
DEPSDIR := .
OFILES := main.o application.o filesystem.o input.o logger.o menu.o archive.o book.o chapter.o path.o pugixml.o layout.o session.o library.o browser.o cover.o preferences.o
FONT_FILES := romfs/fonts/reader-serif.bcfnt romfs/fonts/OFL.txt
_3DSXFLAGS := --smdh=../poket-reader.smdh --romfs=romfs

.PHONY: all

all: ../poket-reader.3dsx

../poket-reader.3dsx: ../poket-reader.elf ../poket-reader.smdh $(FONT_FILES)
../poket-reader.elf: $(OFILES) ../Makefile
../poket-reader.smdh: ../VERSION
menu.o application.o: ../VERSION
$(OFILES): ../Makefile

romfs/fonts:
	@mkdir -p $@

reader-codepoints.txt: ../assets/fonts/codepoints.awk
	awk -f $< > $@

romfs/fonts/reader-serif.bcfnt: ../assets/fonts/Tinos-Regular.ttf reader-codepoints.txt ../scripts/fix_font_metrics.sh | romfs/fonts
	mkbcfnt -s 20 -w reader-codepoints.txt -o $@ $<
	sh ../scripts/fix_font_metrics.sh $@

romfs/fonts/OFL.txt: ../assets/fonts/OFL.txt | romfs/fonts
	cp $< $@

-include $(OFILES:.o=.d)

endif
