# Targets:
#   make                         -> ATmega88PA, 8 MHz
#   make atmega88pa              -> ATmega88PA via AVRISP mkII
#   make atmega328p              -> standalone ATmega328P via AVRISP mkII
#   make nano                    -> Arduino Nano bootloader (no Arduino Core)
#   make flash-isp TARGET=...    -> ISP programming via AVRISP mkII
#   make flash-nano PORT=...     -> Nano serial bootloader programming

TARGET ?= atmega88pa
PROGRAMMER ?= avrispmkII
ISP_PORT ?= usb
PORT ?= /dev/ttyUSB0
BAUD ?= 115200

ifeq ($(TARGET),atmega88pa)
    MCU := atmega88pa
    AVRDUDE_PART := m88p
    DEFAULT_F_CPU := 8000000UL
    ISP_LFUSE := 0xE2
else ifeq ($(TARGET),atmega328p)
    MCU := atmega328p
    AVRDUDE_PART := m328p
    DEFAULT_F_CPU := 8000000UL
    ISP_LFUSE := 0xE2
else ifeq ($(TARGET),nano)
    MCU := atmega328p
    AVRDUDE_PART := m328p
    DEFAULT_F_CPU := 16000000UL
else
    $(error Unknown TARGET '$(TARGET)'. Use atmega88pa, atmega328p or nano)
endif

F_CPU ?= $(DEFAULT_F_CPU)
ifneq ($(F_CPU),$(DEFAULT_F_CPU))
    $(error F_CPU=$(F_CPU) does not match TARGET=$(TARGET) clock ($(DEFAULT_F_CPU)))
endif
CC := avr-gcc
OBJCOPY := avr-objcopy
SIZE := avr-size
AVRDUDE := avrdude

BUILD_DIR := build/$(TARGET)
ELF := $(BUILD_DIR)/generator.elf
HEX := $(BUILD_DIR)/generator.hex
SOURCES := src/main.c src/dds.c src/display.c
OBJECTS := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SOURCES))

CFLAGS := -mmcu=$(MCU) -DF_CPU=$(F_CPU) -std=gnu11 -Os -Wall -Wextra -Wshadow -Wconversion \
          -ffunction-sections -fdata-sections -Iinclude
LDFLAGS := -mmcu=$(MCU) -Wl,--gc-sections

.PHONY: all clean size atmega88pa atmega328p nano flash-isp flash-nano info
all: $(HEX) size

atmega88pa:
	$(MAKE) TARGET=atmega88pa all

atmega328p:
	$(MAKE) TARGET=atmega328p all

nano:
	$(MAKE) TARGET=nano all

$(BUILD_DIR):
	mkdir -p $@

$(BUILD_DIR)/%.o: src/%.c include/config.h include/gpio.h | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(ELF): $(OBJECTS) | $(BUILD_DIR)
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@

$(HEX): $(ELF)
	$(OBJCOPY) -O ihex -R .eeprom $< $@

size: $(ELF)
	$(SIZE) -B $(ELF)

info:
	@echo "TARGET=$(TARGET) MCU=$(MCU) F_CPU=$(F_CPU)"
	@echo "HEX=$(HEX)"

flash-isp: $(HEX)
	@test "$(TARGET)" != "nano" || { echo "Use flash-nano for Nano; its 16 MHz clock and bootloader are preserved" >&2; exit 1; }
	$(AVRDUDE) -p $(AVRDUDE_PART) -c $(PROGRAMMER) -P $(ISP_PORT) -B 10 -U lfuse:w:$(ISP_LFUSE):m -U flash:w:$(HEX):i

flash-nano: $(HEX)
	@test "$(TARGET)" = "nano" || { echo "Use TARGET=nano for flash-nano" >&2; exit 1; }
	$(AVRDUDE) -p m328p -c arduino -P $(PORT) -b $(BAUD) -D -U flash:w:$(HEX):i

clean:
	rm -rf build
	rm -f src/*.o
