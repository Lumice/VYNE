PS5_HOST ?= ps5
PS5_PORT ?= 9021

ifndef PS5_PAYLOAD_SDK
    $(error PS5_PAYLOAD_SDK is undefined)
endif
include $(PS5_PAYLOAD_SDK)/toolchain/prospero.mk

BUILD := build
ELF   := $(BUILD)/shvi_loader.elf

CFLAGS := -Wall -Wextra -g -O2

SRCS := main.c proc.c proc_select.c inject.c

all: $(ELF)

$(ELF): $(SRCS) proc.h inject.h
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(SRCS)

clean:
	rm -rf $(BUILD)

test: $(ELF)
	$(PS5_DEPLOY) -h $(PS5_HOST) -p $(PS5_PORT) $(ELF)

.PHONY: all clean test
