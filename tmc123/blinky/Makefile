# Toolchain
CROSS = arm-none-eabi-
CC = $(CROSS)gcc
LD = $(CROSS)gcc
OBJCOPY = $(CROSS)objcopy
SIZE=$(CROSS)size
GDB=$(CROSS)gdb

# Target chip flags - Cortex-M4 with hardware FPU
CPU_FLAGS = -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16

#compiler flags
CFLAGS = $(CPU_FLAGS)
CFLAGS += -std=c11
CFLAGS += -Wall -Wextra
CFLAGS += -Og -g3 # optimize for debug, full debug info
CFLAGS += -ffunction-sections -fdata-sections #lets linker drop unused functions
CFLAGS += -fno-common
CFLAGS += -ffreestanding # we have no hosted C runtime

#linker flags
LDSCRIPT = tm4c123gh6pm.ld
LDFLAGS = $(CPU_FLAGS)
LDFLAGS += -T$(LDSCRIPT)
LDFLAGS += -nostartfiles # we provide our own startup
LDFLAGS += -Wl,--gc-sections # drop unused sections
LDFLAGS += -Wl,-Map=blinky.map #generate map file (useful for debugging)
LDFLAGS += --specs=nano.specs # use newlib-nano (smaller libc)

# Sources and objects
SRCS = startup.c main.c
OBJS = $(SRCS:.c=.o)

TARGET = blinky

# OPENOCD config

OPENOCD = openocd
OPENOCD_CFG = -f board/ek-tm4c123gxl.cfg

.PHONY: all clean flash debug-server size
all: $(TARGET).elf $(TARGET).bin size

$(TARGET).elf: $(OBJS) $(LDSCRIPT)
	$(LD) $(OBJS) $(LDFLAGS) -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

size: $(TARGET).elf
	$(SIZE) $<

flash: $(TARGET).elf
	$(OPENOCD) $(OPENOCD_CFG) -c "program $(TARGET).elf verify reset exit"

# Starts OpenOCD as a GDB server. Run this in one terminal,
# then connect with arm-none-eabi-gdb in another.
debug-server:
	$(OPENOCD) $(OPENOCD_CFG)

clean:
	rm -f $(OBJS) $(TARGET).elf $(TARGET).bin $(TARGET).map