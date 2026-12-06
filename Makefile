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
APP_ICON := $(if $(BUILDING),../)assets/cia/icon.png
include $(DEVKITARM)/3ds_rules

ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CPPFLAGS := -D__3DS__ -DPOKET_VERSION='"$(APP_VERSION)"' -DPUGIXML_NO_XPATH -I../include -I../vendor/pugixml -I../vendor/stb -I$(CTRULIB)/include -I$(PORTLIBS)/include
CXXFLAGS := $(ARCH) -std=c++17 -O2 -g -Wall -Wextra -mword-relocations -ffunction-sections
LDFLAGS := $(ARCH) -specs=3dsx.specs -g
LIBPATHS := -L$(CTRULIB)/lib -L$(PORTLIBS)/lib
LIBS := -lcitro2d -lcitro3d -lctru -lminizip -lz -lm
LD := $(CXX)
MAKEROM ?= makerom
BANNERTOOL ?= bannertool

ifeq ($(BUILDING),)

.PHONY: all cia cia-safe build-products clean

all cia cia-safe: build-products

build-products: build
	@$(MAKE) --no-print-directory -C build -f ../Makefile BUILDING=1 $(filter all cia cia-safe,$(MAKECMDGOALS))

build:
	@mkdir -p $@

clean:
	@rm -rf build
	@rm -f poket-reader.3dsx poket-reader.elf poket-reader.smdh poket-reader.cia

else

VPATH := ../source ../source/core/application ../source/core/filesystem ../source/core/input ../source/core/logging ../source/ui ../source/epub ../source/reader ../source/library ../vendor/pugixml
DEPSDIR := .
OFILES := main.o application.o filesystem.o input.o logger.o menu.o archive.o book.o chapter.o path.o pugixml.o layout.o session.o library.o browser.o cover.o preferences.o
FONT_FILES := romfs/fonts/reader-serif.bcfnt romfs/fonts/OFL.txt
_3DSXFLAGS := --smdh=../poket-reader.smdh --romfs=romfs

.PHONY: all cia cia-safe

all: ../poket-reader.3dsx
cia: ../poket-reader.cia
cia-safe: poket-reader-no-banner.cia

CIA_VERSION := $(subst ., ,$(APP_VERSION))
CIA_RSF := ../assets/cia/poket-reader.rsf
CIA_ASSETS := ../assets/cia/banner.png ../assets/cia/banner.wav
CIA_PACKED_VERSION = $(word 1,$(CIA_VERSION)) * 1024 + $(word 2,$(CIA_VERSION)) * 16 + $(word 3,$(CIA_VERSION))
CIA_INPUTS := ../poket-reader.elf ../poket-reader.smdh $(CIA_RSF) $(FONT_FILES) ../VERSION
CIA_COMMON = -f cia -target t -o $@ -elf ../poket-reader.elf -rsf $(CIA_RSF) -icon ../poket-reader.smdh -exefslogo

cia-banner.bnr: $(CIA_ASSETS) ../Makefile
	"$(BANNERTOOL)" makebanner -i $(word 1,$(CIA_ASSETS)) -a $(word 2,$(CIA_ASSETS)) -o $@

../poket-reader.cia poket-reader-no-banner.cia: $(CIA_INPUTS)
	@set -- $(CIA_VERSION); test "$$#" -eq 3 && test "$$1" -ge 0 && test "$$1" -le 63 \
		&& test "$$2" -ge 0 && test "$$2" -le 63 && test "$$3" -ge 0 && test "$$3" -le 15
	"$(MAKEROM)" $(CIA_COMMON) $(CIA_BANNER_FLAGS) -ver "$$(( $(CIA_PACKED_VERSION) + $(CIA_TEST_INCREMENT) ))"

../poket-reader.cia: CIA_BANNER_FLAGS = -banner cia-banner.bnr
../poket-reader.cia: CIA_TEST_INCREMENT = 0
../poket-reader.cia: cia-banner.bnr
poket-reader-no-banner.cia: CIA_TEST_INCREMENT = 3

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
