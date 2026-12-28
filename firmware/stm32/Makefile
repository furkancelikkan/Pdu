# NUCLEO-F401RE icin PDU firmware'i.  Kullanim:
#   ./fetch_deps.sh && make            -> build/pdu_fw.elf/.bin/.hex
#   make flash                          -> st-flash ile yukle (st-link araclari gerekli)
TARGET  = pdu_fw
BUILD   = build
DEPS    = deps
PREFIX ?= arm-none-eabi-
CC      = $(PREFIX)gcc
OBJCOPY = $(PREFIX)objcopy
SIZE    = $(PREFIX)size

HAL_SRC = $(addprefix $(DEPS)/hal/Src/, stm32f4xx_hal.c stm32f4xx_hal_cortex.c stm32f4xx_hal_rcc.c \
          stm32f4xx_hal_rcc_ex.c stm32f4xx_hal_gpio.c stm32f4xx_hal_adc.c stm32f4xx_hal_uart.c \
          stm32f4xx_hal_dma.c stm32f4xx_hal_pwr.c stm32f4xx_hal_pwr_ex.c stm32f4xx_hal_flash.c \
          stm32f4xx_hal_flash_ex.c)
C_SRC = src/main.c src/pdu_board.c src/stm32f4xx_it.c ../core/pdu_core.c \
        $(DEPS)/dev/Source/Templates/system_stm32f4xx.c $(HAL_SRC)
ASM_SRC = $(DEPS)/dev/Source/Templates/gcc/startup_stm32f401xe.s

MCU   = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
DEFS  = -DSTM32F401xE -DUSE_HAL_DRIVER
INCS  = -Iinc -I../core -I$(DEPS)/hal/Inc -I$(DEPS)/dev/Include -I$(DEPS)/core/Include
CFLAGS = $(MCU) $(DEFS) $(INCS) -std=gnu11 -Os -g3 -Wall -Wextra -ffunction-sections -fdata-sections
LDFLAGS = $(MCU) -TSTM32F401RETx_FLASH.ld --specs=nano.specs --specs=nosys.specs \
          -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map -Wl,--print-memory-usage

OBJ = $(addprefix $(BUILD)/,$(notdir $(C_SRC:.c=.o))) $(addprefix $(BUILD)/,$(notdir $(ASM_SRC:.s=.o)))
vpath %.c $(sort $(dir $(C_SRC)))
vpath %.s $(sort $(dir $(ASM_SRC)))

all: $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin $(BUILD)/$(TARGET).hex

# Bizim kodumuz -Werror ile; ST kaynaklari uyarilariyla birlikte derlenir.
$(BUILD)/main.o $(BUILD)/pdu_board.o $(BUILD)/stm32f4xx_it.o $(BUILD)/pdu_core.o: CFLAGS += -Werror
$(BUILD)/%.o: %.c | $(BUILD)
	$(CC) -c $(CFLAGS) $< -o $@
$(BUILD)/%.o: %.s | $(BUILD)
	$(CC) -c $(MCU) $< -o $@
$(BUILD)/$(TARGET).elf: $(OBJ)
	$(CC) $(OBJ) $(LDFLAGS) -o $@
	$(SIZE) $@
$(BUILD)/%.bin: $(BUILD)/%.elf
	$(OBJCOPY) -O binary $< $@
$(BUILD)/%.hex: $(BUILD)/%.elf
	$(OBJCOPY) -O ihex $< $@
$(BUILD):
	mkdir -p $@
flash: $(BUILD)/$(TARGET).bin
	st-flash --reset write $< 0x08000000
clean:
	rm -rf $(BUILD)
.PHONY: all clean flash
