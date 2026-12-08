# Имя проекта и роль платы
TARGET = CAN
ROLE ?= TX
ifneq ($(ROLE),TX)
ifneq ($(ROLE),RX)
$(error ROLE must be TX or RX)
endif
endif
SERIAL_RX ?=
SERIAL_TX ?=
SERIAL ?= $(SERIAL_$(ROLE))
# Системные файлы находятся внутри проекта
CMSIS_PATH ?= CMSIS
STMDEVICES_PATH ?= STMDevices
CORE_INC ?= $(CMSIS_PATH)/Include
DEVICE_INC ?= $(CMSIS_PATH)/Devices/STM32F4xx/Inc
DEVICE_MCU_INC ?= $(DEVICE_INC)/STM32F429xx
SYSTEM_SRC ?= $(CMSIS_PATH)/Devices/STM32F4xx/Src/system_stm32f4xx.c
STARTUP_SRC ?= $(STMDEVICES_PATH)/STM32F429xx/startup_stm32f429xx.s

PREFIX ?= arm-none-eabi-
CC = $(PREFIX)gcc
AS = $(PREFIX)gcc -x assembler-with-cpp
CP = $(PREFIX)objcopy
SZ = $(PREFIX)size
CPU = -mcpu=cortex-m4
MCU = $(CPU) -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
C_DEFS = -DSTM32F429xx -DBOARD_ROLE_$(ROLE)
C_INCLUDES = -Iinc -I$(DEVICE_INC) -I$(DEVICE_MCU_INC) -I$(CORE_INC)
C_SOURCES = src/main.c src/board.c src/can.c src/encoder.c src/telemetry.c src/irqhandlers.c $(SYSTEM_SRC)
ASM_SOURCES = $(STARTUP_SRC)
OPT = -Og
CFLAGS = $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -g3 -gdwarf-2 -fno-omit-frame-pointer -fno-inline -Wall -Wextra -Wshadow -fdata-sections -ffunction-sections
CFLAGS += -MMD -MP -MF"$(@:%.o=%.d)"
LDSCRIPT ?= $(STMDEVICES_PATH)/STM32F429xx/STM32F429ZITx_FLASH.ld
LIBS = -lc -lm
LDFLAGS = $(MCU) -specs=nano.specs -T$(LDSCRIPT) $(LIBS) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections

BUILD_DIR = build_$(ROLE)
OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile $(LDSCRIPT)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(CP) -O ihex $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(CP) -O binary -S $< $@

ifeq ($(OS),Windows_NT)
  MKDIR = cmd /c mkdir
  RMDIR = cmd /c rmdir /s /q
else
  MKDIR = mkdir -p
  RMDIR = rm -fR
endif

$(BUILD_DIR):
	$(MKDIR) $@

clean:
	-$(RMDIR) build_TX
	-$(RMDIR) build_RX

flash: $(BUILD_DIR)/$(TARGET).elf
	$(if $(strip $(SERIAL)),,$(error Specify SERIAL=<ST-LINK serial> for selected board))
	openocd -f interface/stlink.cfg -c "adapter serial $(SERIAL)" -f target/stm32f4x.cfg -c "program $(BUILD_DIR)/$(TARGET).elf verify reset exit"

.PHONY: all clean flash
-include $(wildcard $(BUILD_DIR)/*.d)
