MCU       ?= atmega88
F_CPU     ?= 8000000UL
CC        := avr-gcc
OBJCOPY   := avr-objcopy
SIZE      := avr-size
CFLAGS    := -mmcu=$(MCU) -DF_CPU=$(F_CPU) -std=gnu11 -Os -Wall -Wextra -Wshadow -Wconversion -ffunction-sections -fdata-sections -Iinclude
LDFLAGS   := -mmcu=$(MCU) -Wl,--gc-sections
SOURCES   := src/main.c src/dds.c src/display.c
OBJECTS   := $(SOURCES:.c=.o)
TARGET    := build/generator
PROGRAMMER ?= avrispmkII
PORT      ?= usb

.PHONY: all clean size flash
all: $(TARGET).hex size

build:
	mkdir -p build

$(TARGET).elf: $(OBJECTS) | build
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex -R .eeprom $< $@

src/%.o: src/%.c include/config.h | build
	$(CC) $(CFLAGS) -c $< -o $@

size: $(TARGET).elf
	$(SIZE) -B $(TARGET).elf

flash: $(TARGET).hex
	avrdude -p m88 -c $(PROGRAMMER) -P $(PORT) -U flash:w:$(TARGET).hex:i

clean:
	rm -f src/*.o
	rm -rf build
