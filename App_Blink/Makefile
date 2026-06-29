# Makefile for App_Blink - STM32F411 application above the HID bootloader.
#
#   make            build app.elf / app.bin / app.hex
#   make flash      build, then flash app.bin via the WeAct HID CLI
#   make clean      remove build artefacts
#
# Flashing requires the board to be in the bootloader (hold KEY, then reset)
# and the CLI built in ../Cli.

PREFIX  = arm-none-eabi-
CC      = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size

TARGET  = app
SOURCES = startup.c main.c
LDSCRIPT = app.ld

CPUFLAGS = -mcpu=cortex-m4 -mthumb
CFLAGS   = $(CPUFLAGS) -Wall -Wextra -Os -ffreestanding \
           -ffunction-sections -fdata-sections -g
LDFLAGS  = $(CPUFLAGS) -T$(LDSCRIPT) -nostdlib -Wl,--gc-sections \
           -Wl,-Map=$(TARGET).map

CLI    = ../Cli/WeAct_HID_Flash-CLI
OBJECTS = $(SOURCES:.c=.o)

all: $(TARGET).bin $(TARGET).hex
	$(SIZE) $(TARGET).elf

$(TARGET).elf: $(OBJECTS) $(LDSCRIPT)
	$(CC) $(LDFLAGS) $(OBJECTS) -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(TARGET).hex: $(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

flash: $(TARGET).bin
	$(CLI) $(TARGET).bin reboot

clean:
	rm -f $(OBJECTS) $(TARGET).elf $(TARGET).bin $(TARGET).hex $(TARGET).map

.PHONY: all flash clean
