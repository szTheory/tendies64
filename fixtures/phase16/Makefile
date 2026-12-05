N64_INST ?=
BUILD_DIR ?= .
SOURCE_DIR ?= .

ifeq ($(strip $(N64_INST)),)
$(error N64_INST must identify the reviewed libdragon installation)
endif

ifeq ($(strip $(N64_ROM_HEADER)),)
$(error N64_ROM_HEADER is required; refusing the stock/default IPL3 path)
endif

ifneq ($(words $(N64_ROM_HEADER)),1)
$(error N64_ROM_HEADER must be one path without whitespace)
endif

ifeq ($(shell test -f "$(N64_ROM_HEADER)" && test -s "$(N64_ROM_HEADER)" && printf yes),)
$(error N64_ROM_HEADER must name an existing nonempty regular file)
endif

N64_ROM_TITLE = "TENDIES64 PHASE16"
N64_ROM_ELFCOMPRESS = 1
CFLAGS += -UNDEBUG

OBJS = $(BUILD_DIR)/guest.o

.PHONY: all
all: libdragon-guest.z64

$(BUILD_DIR)/libdragon-guest.elf: $(OBJS)

include $(N64_INST)/include/n64.mk
