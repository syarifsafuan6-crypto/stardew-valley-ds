# Stardew Valley DS - homebrew prototype
# Requires devkitPro devkitARM and libnds.

ifeq ($(strip $(DEVKITARM)),)
$(error DEVKITARM is not set. Install devkitPro/devkitARM first.)
endif

TARGET   := stardew_valley_ds
BUILD    := build
SOURCES  := src
DATA     := data
INCLUDES :=

ARCH     := -mthumb -mthumb-interwork
CFLAGS   := -g -Wall -O2 -ffunction-sections $(ARCH) $(INCLUDES) -DARM9
CXXFLAGS := $(CFLAGS) -fno-rtti -fno-exceptions
ASFLAGS  := -g $(ARCH)
LDFLAGS  := -specs=ds_arm9.specs -g $(ARCH) -Wl,-Map,$(notdir $*.map)
LIBS     := -lfat -lnds9

CFILES   := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.c)))
CPPFILES := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.cpp)))
SFILES   := $(foreach dir,$(SOURCES),$(notdir $(wildcard $(dir)/*.s)))
OFILES   := $(addprefix $(BUILD)/,$(CFILES:.c=.o)) \
           $(addprefix $(BUILD)/,$(CPPFILES:.cpp=.o)) \
           $(addprefix $(BUILD)/,$(SFILES:.s=.o))
VPATH    := $(foreach dir,$(SOURCES),$(CURDIR)/$(dir))

.PHONY: all clean
all: $(TARGET).nds

$(BUILD):
	@mkdir -p $@

$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/%.o: %.cpp | $(BUILD)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/%.o: %.s | $(BUILD)
	$(CC) $(ASFLAGS) -c $< -o $@

$(TARGET).elf: $(OFILES)
	$(CC) $(LDFLAGS) $(OFILES) $(LIBS) -o $@

$(TARGET).nds: $(TARGET).elf
	$(NDSTOOL) -c $@ -9 $(TARGET).elf

clean:
	rm -rf $(BUILD) $(TARGET).elf $(TARGET).nds

include $(DEVKITARM)/ds_rules
