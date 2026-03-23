.SUFFIXES:

ifeq ($(strip $(DEVKITPRO)),)
$(error "Please set DEVKITPRO in your environment. export DEVKITPRO=<path to>devkitPro")
endif

DEVKITARM := $(DEVKITPRO)/devkitARM
include $(DEVKITARM)/ds_rules

GAME_TITLE    := MINERVA
GAME_SUBTITLE1 := The Myrient Archive
GAME_SUBTITLE2 := A DS Adventure
GAME_ICON     := /c/minerva/icon.bmp
ARM7          := $(DEVKITPRO)/calico/bin/ds7_ragdoll.elf

TARGET   := minerva
BUILD    := build
SOURCES  := source
INCLUDES := include
ARCH     := -mthumb -mthumb-interwork

CFLAGS   := -g -Wall -O2 -march=armv5te -mtune=arm946e-s \
            -fomit-frame-pointer -ffast-math $(ARCH)
CFLAGS   += $(INCLUDE) -DARM9
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions
ASFLAGS  := -g $(ARCH)
LDFLAGS   = -specs=ds_arm9.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)
LIBS     := -lnds9 -lfat
LIBDIRS  := $(LIBNDS)

ifneq ($(BUILD),$(notdir $(CURDIR)))

export OUTPUT   := $(CURDIR)/$(TARGET)
export VPATH    := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))
export DEPSDIR  := $(CURDIR)/$(BUILD)
CFILES          := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(CURDIR)/$(dir)/*.c)))
export LD       := $(CC)
export OFILES   := $(CFILES:.c=.o)
export INCLUDE  := $(foreach dir,$(INCLUDES),-I$(CURDIR)/$(dir)) \
                   $(foreach dir,$(LIBDIRS),-I$(dir)/include) \
                   -I$(CURDIR)/$(BUILD)
export LIBPATHS := $(foreach dir,$(LIBDIRS),-L$(dir)/lib)

.PHONY: $(BUILD) clean

$(BUILD):
	@[ -d $@ ] || mkdir -p $@
	@$(MAKE) --no-print-directory -C $(BUILD) -f $(CURDIR)/Makefile

clean:
	@echo Cleaning...
	@rm -fr $(BUILD) $(TARGET).elf $(TARGET).nds

else

DEPENDS := $(OFILES:.o=.d)

$(OUTPUT).nds: $(OUTPUT).elf
	@ndstool -c $@ -9 $< -7 $(ARM7) \
		-b $(GAME_ICON) \
		"$(GAME_TITLE);$(GAME_SUBTITLE1);$(GAME_SUBTITLE2)"
	@echo Built: minerva.nds

$(OUTPUT).elf: $(OFILES)

-include $(DEPENDS)

endif
