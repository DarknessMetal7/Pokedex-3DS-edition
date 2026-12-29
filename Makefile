## Pokedex 3DS edition — Makefile (baseado no do Tomodachi V4.3,
## que compila e gera .cia/.3dsx/.smdh no GitHub Actions).
## O ponto critico e o HFILES: a header gerada pelo bin2o
## (build/sprites_t3x.h) PRECISA estar listada, senao o make pode
## tentar compilar main.c antes de gerar a header (o template padrao
## so lista a header do tex3ds). Ver estudo em
## ~/workspace/research_notes/3ds-homebrew-study-20261204.md.

.SUFFIXES:

ifeq ($(strip $(DEVKITARM)),)
$(error "Please set DEVKITARM in your environment. export DEVKITARM=<path to>devkitARM")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

TARGET := Pokedex3DSEdition
BUILD := build
SOURCES := source
DATA := data
# Sprites EMBUTIDOS (Guigo, 2026-12-07): os 1.025 PNGs vao em romfs:/sprites/
# (ver source/sprite.c). O diretorio romfs/ e empacotado no .3dsx pelo
# 3dsxtool (--romfs, abaixo) e no .cia pelo proprio makerom, que o monta
# a partir do diretorio (RSF RomFs.RootPath em PokedexReal.rsf — ver o
# comentario la: NUNCA alimentar o makerom com romfs.bin do mkromfs3ds).
# Os PNGs sao extraidos de tools/sprites.zip para romfs/sprites/ pelo
# workflow do Actions ANTES do make — sem eles o app compila igual,
# mas mostra o emblema do tipo (o sprite.c le romfs:/sprites).
ROMFS := romfs
GRAPHICS := gfx
GFXBUILD := $(BUILD)
INCLUDES := include

APP_TITLE := Pokedex 3DS edition
APP_DESCRIPTION := Pokedex Nacional completa para 3DS v1.1.0
APP_AUTHOR := DarknessMetal7
ICON := icon.png

ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft

CFLAGS := -g -O2 -w -mword-relocations -ffunction-sections -fdata-sections $(ARCH)
CFLAGS += -Wno-error -Wno-format -Wno-int-conversion -Wno-misleading-indentation -Wno-unused-parameter -Wno-unused-variable
CFLAGS += $(INCLUDE) -D__3DS__ -DARM11 -D_3DS

CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++17

ASFLAGS := -g $(ARCH)

LDFLAGS = -specs=3dsx.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS := -lcitro2d -lcitro3d -lctru -lm

LIBDIRS := $(PORTLIBS) $(CTRULIB)

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT := $(CURDIR)/$(TARGET)
export TOPDIR := $(CURDIR)
export VPATH := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir)) $(foreach dir,$(DATA),$(CURDIR)/$(dir)) $(foreach dir,$(GRAPHICS),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
BINFILES := $(foreach dir,$(DATA),$(notdir $(wildcard $(dir)/*.*)))
GFXFILES := $(foreach dir,$(GRAPHICS),$(notdir $(wildcard $(dir)/*.t3s)))
T3XFILES := $(GFXFILES:.t3s=.t3x)

ifeq ($(strip $(CPPFILES)),)
export LD := $(CC)
else
export LD := $(CXX)
endif

export OFILES_SOURCES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export OFILES_BIN := $(addsuffix .o,$(BINFILES)) $(addsuffix .o,$(T3XFILES))
export OFILES := $(OFILES_BIN) $(OFILES_SOURCES)
export HFILES := $(addsuffix .h,$(subst .,_,$(BINFILES))) $(GFXFILES:.t3s=.h) $(T3XFILES:.t3x=_t3x.h)

export INCLUDE := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) $(foreach dir,$(LIBDIRS),-I$(dir)/include) -I$(CURDIR)/$(BUILD)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)
export _3DSXDEPS := $(if $(NO_SMDH),,$(OUTPUT).smdh)

ifeq ($(strip $(ICON)),)
icons := $(wildcard *.png)
ifneq (,$(findstring $(TARGET).png,$(icons)))
export APP_ICON := $(TOPDIR)/$(TARGET).png
else
ifneq (,$(findstring icon.png,$(icons)))
export APP_ICON := $(TOPDIR)/icon.png
endif
endif
else
export APP_ICON := $(TOPDIR)/$(ICON)
endif

ifeq ($(strip $(NO_SMDH)),)
export _3DSXFLAGS += --smdh=$(CURDIR)/$(TARGET).smdh
endif

# Sprites embutidos (romfs): mesmo padrao do Makefile do PKSM e do
# Pokemon Save Editor V2 — empacota o diretorio romfs/ dentro do
# .3dsx. Sem isto, romfsInit() no app nao encontra romfs:/sprites/
# e a grade mostra so o emblema do tipo.
ifneq ($(strip $(ROMFS)),)
export _3DSXFLAGS += --romfs=$(CURDIR)/$(ROMFS)
endif

.PHONY: all clean

all: $(BUILD)
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

$(BUILD):
	@mkdir -p $@

clean:
	@echo clean ...
	@rm -fr $(BUILD) $(TARGET).3dsx $(OUTPUT).smdh $(TARGET).elf

else

$(OUTPUT).3dsx : $(OUTPUT).elf $(_3DSXDEPS)
$(OFILES_SOURCES) : $(HFILES)
$(OUTPUT).elf : $(OFILES)
%.bin.o %_bin.h : %.bin
	@echo $(notdir $<)
	@$(bin2o)
.PRECIOUS: %.t3x
%.t3x.o %_t3x.h : %.t3x
	@echo $(notdir $<)
	@$(bin2o)
%.t3x %.h : %.t3s
	@echo $(notdir $<)
	@tex3ds -i $< -H $*.h -o $*.t3x
-include $(DEPSDIR)/*.d

endif
