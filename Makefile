PROJECT := ch32x035-freertos

TOOLCHAIN_ROOT ?=
CROSS_COMPILE ?= riscv32-wch-elf-

CC := $(TOOLCHAIN_ROOT)$(CROSS_COMPILE)gcc
OBJCOPY := $(TOOLCHAIN_ROOT)$(CROSS_COMPILE)objcopy
SIZE := $(TOOLCHAIN_ROOT)$(CROSS_COMPILE)size

WCHISP ?= wchisp
OPENOCD_DIR ?=
OPENOCD ?= $(OPENOCD_DIR)openocd
OPENOCD_CFG ?= $(OPENOCD_DIR)wch-riscv.cfg
PICOCOM ?= picocom
SERIAL_PORT ?= /dev/ttyUSB0
SERIAL_BAUD ?= 115200

BUILD_DIR := build
FIRMWARE_DIR := firmware
SDK_DIR := vendor/EVT/EXAM/SRC
FREERTOS_DIR := third_party/FreeRTOS-Kernel
WCH_FREERTOS_DIR := vendor/EVT/EXAM/FreeRTOS/FreeRTOS_Core
WCH_PORT_DIR := $(WCH_FREERTOS_DIR)/FreeRTOS/portable/GCC/RISC-V

ELF := $(BUILD_DIR)/$(PROJECT).elf
HEX := $(BUILD_DIR)/$(PROJECT).hex
BIN := $(BUILD_DIR)/$(PROJECT).bin
MAP := $(BUILD_DIR)/$(PROJECT).map

C_SOURCES := \
	$(FIRMWARE_DIR)/main.c \
	$(FIRMWARE_DIR)/system_ch32x035.c \
	$(FIRMWARE_DIR)/display/graphic.c \
	$(FIRMWARE_DIR)/display/oled.c \
	$(FIRMWARE_DIR)/display/wirecube.c \
	$(FIRMWARE_DIR)/hal/i2c.c \
	$(SDK_DIR)/Core/core_riscv.c \
	$(SDK_DIR)/Debug/debug.c \
	$(SDK_DIR)/Peripheral/src/ch32x035_dbgmcu.c \
	$(SDK_DIR)/Peripheral/src/ch32x035_gpio.c \
	$(SDK_DIR)/Peripheral/src/ch32x035_i2c.c \
	$(SDK_DIR)/Peripheral/src/ch32x035_misc.c \
	$(SDK_DIR)/Peripheral/src/ch32x035_rcc.c \
	$(SDK_DIR)/Peripheral/src/ch32x035_usart.c \
	$(FREERTOS_DIR)/croutine.c \
	$(FREERTOS_DIR)/event_groups.c \
	$(FREERTOS_DIR)/list.c \
	$(FREERTOS_DIR)/queue.c \
	$(FREERTOS_DIR)/stream_buffer.c \
	$(FREERTOS_DIR)/tasks.c \
	$(FREERTOS_DIR)/timers.c \
	$(FREERTOS_DIR)/portable/MemMang/heap_4.c \
	$(WCH_PORT_DIR)/port.c

ASM_SOURCES := \
	$(WCH_PORT_DIR)/portASM.S \
	$(WCH_FREERTOS_DIR)/Startup/startup_ch32x035.S

OBJECTS := $(addprefix $(BUILD_DIR)/,$(C_SOURCES:.c=.o))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(ASM_SOURCES:.S=.o))
DEPENDENCIES := $(OBJECTS:.o=.d)

INCLUDES := \
	-I$(FIRMWARE_DIR) \
	-I$(SDK_DIR)/Core \
	-I$(SDK_DIR)/Debug \
	-I$(SDK_DIR)/Peripheral/inc \
	-I$(FREERTOS_DIR)/include \
	-I$(WCH_FREERTOS_DIR)/User \
	-I$(WCH_PORT_DIR) \
	-I$(WCH_PORT_DIR)/chip_specific_extensions/RV32I_PFIC_no_extensions

ARCH_FLAGS := -march=rv32imac_xw -mabi=ilp32 -msave-restore
COMMON_FLAGS := $(ARCH_FLAGS) -msmall-data-limit=8 -Os -g3 \
	-fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections \
	-fno-common
CFLAGS := $(COMMON_FLAGS) -std=gnu99 -Wall -Wextra -Wunused \
	-Wuninitialized $(INCLUDES) -MMD -MP
ASFLAGS := $(ARCH_FLAGS) -x assembler-with-cpp \
	-I$(WCH_PORT_DIR) \
	-I$(WCH_PORT_DIR)/chip_specific_extensions/RV32I_PFIC_no_extensions
LDFLAGS := $(ARCH_FLAGS) -T $(WCH_FREERTOS_DIR)/Ld/Link.ld -nostartfiles \
	-Wl,--gc-sections,-Map=$(MAP) --specs=nano.specs --specs=nosys.specs -lm

.PHONY: all clean flash flash-isp flash-openocd info monitor

all: $(HEX) $(BIN)

$(BUILD_DIR)/%.o: %.c
	@mkdir -p $(dir $@)
	"$(CC)" $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/%.o: %.S
	@mkdir -p $(dir $@)
	"$(CC)" $(ASFLAGS) -c $< -o $@

$(ELF): $(OBJECTS)
	"$(CC)" $(OBJECTS) $(LDFLAGS) -o $@
	"$(SIZE)" $@

$(HEX): $(ELF)
	"$(OBJCOPY)" -O ihex $< $@

$(BIN): $(ELF)
	"$(OBJCOPY)" -O binary $< $@

flash: $(HEX)
	$(WCHISP) flash $(HEX)

flash-isp: $(HEX)
	$(WCHISP) flash $<

flash-openocd: $(ELF)
	$(OPENOCD) -f $(OPENOCD_CFG) -c "program $< verify reset exit"

info:
	$(WCHISP) info

monitor:
	$(PICOCOM) --baud $(SERIAL_BAUD) $(SERIAL_PORT)

clean:
	rm -rf $(BUILD_DIR)

-include $(DEPENDENCIES)
