#---------------------------------------------------------------------------------
# Flow Free 3DS
#---------------------------------------------------------------------------------
.SUFFIXES:

ifeq ($(strip $(DEVKITARM)),)
$(error "Define DEVKITARM: export DEVKITARM=/opt/devkitpro/devkitARM")
endif

TOPDIR ?= $(CURDIR)
include $(DEVKITARM)/3ds_rules

TARGET      := flowfree3ds
BUILD       := build
SOURCES     := source
INCLUDES    := source
ROMFS       := romfs

APP_TITLE       := flow3ds
APP_DESCRIPTION := Flow Free for the Nintendo 3DS
APP_AUTHOR      := Homebrew

MAKEROM    ?= makerom
BANNERTOOL ?= bannertool

BANNER_CGFX := $(TOPDIR)/resources/banner_optimized.cgfx
BANNER_WAV  := $(TOPDIR)/resources/banner.wav
BANNER_BNR  := $(TOPDIR)/$(BUILD)/banner.bnr

CIA_SMDH := $(TOPDIR)/$(BUILD)/flowfree3ds.smdh

RSF := $(TOPDIR)/resources/flowfree3ds.rsf

ARCH     := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mtp=soft
CFLAGS   := -g -Wall -O2 -mword-relocations -ffunction-sections $(ARCH)
CFLAGS   += $(INCLUDE) -D__3DS__
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions -std=gnu++17
ASFLAGS  := -g $(ARCH)
LDFLAGS   = -specs=3dsx.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)

LIBS    := -lcitro2d -lcitro3d -lctru -lm
LIBDIRS := $(PORTLIBS) $(CTRULIB)

#---------------------------------------------------------------------------------
ifneq ($(BUILD),$(notdir $(CURDIR)))
#---------------------------------------------------------------------------------
export OUTPUT  := $(CURDIR)/$(TARGET)
export TOPDIR  := $(CURDIR)
export VPATH   := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR := $(CURDIR)/$(BUILD)

CFILES   := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES   := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))

export LD := $(CXX)
export OFILES := $(CPPFILES:.cpp=.o) $(CFILES:.c=.o) $(SFILES:.s=.o)
export HFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.h)))

export INCLUDE  := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
                   $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                   -I$(CURDIR)/$(BUILD)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

export APP_ICON := $(TOPDIR)/resources/icon.png
export _3DSXDEPS := $(OUTPUT).smdh
export _3DSXFLAGS += --smdh=$(OUTPUT).smdh
ifneq ($(ROMFS),)
export _3DSXFLAGS += --romfs=$(CURDIR)/$(ROMFS)
endif

.PHONY: all clean cia

all: $(BUILD)

$(BUILD):
	@mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo cleaning ...
	@rm -fr $(BUILD) $(TARGET).3dsx $(OUTPUT).smdh $(TARGET).elf


#---------------------------------------------------------------------------------
# Make CIA
#---------------------------------------------------------------------------------

cia: all
	@mkdir -p $(BUILD)

	@$(BANNERTOOL) makebanner \
		-ci "$(BANNER_CGFX)" \
		-a "$(BANNER_WAV)" \
		-o "$(BANNER_BNR)"

	@$(BANNERTOOL) makesmdh \
		-s "$(APP_TITLE)" \
		-l "$(APP_DESCRIPTION)" \
		-p "$(APP_AUTHOR)" \
		-f "visible,allow3d,recordusage,extendedbanner" \
		-i "$(APP_ICON)" \
		-o "$(CIA_SMDH)"

	@$(MAKEROM) -f cia -o "$(TARGET).cia" \
		-elf "$(TARGET).elf" \
		-rsf "$(RSF)" \
		-target t \
		-exefslogo \
		-icon "$(CIA_SMDH)" \
		-banner "$(BANNER_BNR)" \
		-major 1 -minor 0 -micro 0

	@echo CIA: $(TARGET).cia

#---------------------------------------------------------------------------------
else
#---------------------------------------------------------------------------------
DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).3dsx : $(OUTPUT).elf $(_3DSXDEPS)
$(OUTPUT).elf  : $(OFILES)
$(OFILES)      : $(HFILES)

$(OUTPUT).smdh : $(APP_ICON) $(MAKEFILE_LIST)
	@smdhtool --create "$(APP_TITLE)" "$(APP_DESCRIPTION)" "$(APP_AUTHOR)" $(APP_ICON) $@
	@echo made $(notdir $@)

-include $(DEPENDS)

#---------------------------------------------------------------------------------
endif
#---------------------------------------------------------------------------------
