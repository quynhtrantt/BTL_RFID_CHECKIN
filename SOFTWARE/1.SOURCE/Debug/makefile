################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include Drivers/STM32F1xx_HAL_Driver/subdir.mk
-include Dev/M5_test/subdir.mk
-include Dev/M4_MiddleWare/thirdparty/subdir.mk
-include Dev/M4_MiddleWare/event/subdir.mk
-include Dev/M4_MiddleWare/FreeRTOS/portable/subdir.mk
-include Dev/M4_MiddleWare/FreeRTOS/subdir.mk
-include Dev/M4_MiddleWare/subdir.mk
-include Dev/M3_DRIVER/DEVICES/driver_rfid/subdir.mk
-include Dev/M3_DRIVER/DEVICES/driver_pcf8574/subdir.mk
-include Dev/M3_DRIVER/DEVICES/driver_mcp/subdir.mk
-include Dev/M3_DRIVER/DEVICES/driver_lcd/subdir.mk
-include Dev/M3_DRIVER/COMPONENT/driver_uart/subdir.mk
-include Dev/M3_DRIVER/COMPONENT/driver_spi/subdir.mk
-include Dev/M3_DRIVER/COMPONENT/driver_i2c/subdir.mk
-include Dev/M3_DRIVER/COMPONENT/driver_gpio/subdir.mk
-include Dev/M2_BSP/bsp_uart/subdir.mk
-include Dev/M2_BSP/bsp_rfid/subdir.mk
-include Dev/M2_BSP/bsp_mcp/subdir.mk
-include Dev/M2_BSP/bsp_led/subdir.mk
-include Dev/M2_BSP/bsp_lcd/subdir.mk
-include Dev/M2_BSP/bsp_keypad/subdir.mk
-include Dev/M2_BSP/bsp_buzzer/subdir.mk
-include Dev/M2_BSP/bsp_button/subdir.mk
-include Dev/M0_APP/app_system/subdir.mk
-include Dev/M0_APP/app_rfid/subdir.mk
-include Dev/M0_APP/app_lcd/subdir.mk
-include Dev/M0_APP/app_keypad/subdir.mk
-include Dev/M0_APP/app_doorlock/subdir.mk
-include Dev/M0_APP/app_control/subdir.mk
-include Dev/M0_APP/app_command/subdir.mk
-include Dev/M0_APP/app_clock/subdir.mk
-include Dev/M0_APP/app_button/subdir.mk
-include Dev/M0_APP/subdir.mk
-include Core/Startup/subdir.mk
-include Core/Src/subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(S_DEPS)),)
-include $(S_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

OPTIONAL_TOOL_DEPS := \
$(wildcard ../makefile.defs) \
$(wildcard ../makefile.init) \
$(wildcard ../makefile.targets) \


BUILD_ARTIFACT_NAME := BTL_RFID_CHECKIN
BUILD_ARTIFACT_EXTENSION := elf
BUILD_ARTIFACT_PREFIX :=
BUILD_ARTIFACT := $(BUILD_ARTIFACT_PREFIX)$(BUILD_ARTIFACT_NAME)$(if $(BUILD_ARTIFACT_EXTENSION),.$(BUILD_ARTIFACT_EXTENSION),)

# Add inputs and outputs from these tool invocations to the build variables 
EXECUTABLES += \
BTL_RFID_CHECKIN.elf \

MAP_FILES += \
BTL_RFID_CHECKIN.map \

SIZE_OUTPUT += \
default.size.stdout \

OBJDUMP_LIST += \
BTL_RFID_CHECKIN.list \

OBJCOPY_HEX += \
BTL_RFID_CHECKIN.hex \


# All Target
all: main-build

# Main-build Target
main-build: BTL_RFID_CHECKIN.elf secondary-outputs

# Tool invocations
BTL_RFID_CHECKIN.elf BTL_RFID_CHECKIN.map: $(OBJS) $(USER_OBJS) D:\file\ bai\ hoc\LAP\ TRINH\ HE\ THONG\ NHUNG\SOFTWARE\1.SOURCE\STM32F103C8TX_FLASH.ld makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-gcc -o "BTL_RFID_CHECKIN.elf" @"objects.list" $(USER_OBJS) $(LIBS) -mcpu=cortex-m3 -T"D:\file bai hoc\LAP TRINH HE THONG NHUNG\SOFTWARE\1.SOURCE\STM32F103C8TX_FLASH.ld" --specs=nosys.specs -Wl,-Map="BTL_RFID_CHECKIN.map" -Wl,--gc-sections -static --specs=nano.specs -mfloat-abi=soft -mthumb -Wl,--start-group -lc -lm -Wl,--end-group
	@echo 'Finished building target: $@'
	@echo ' '

default.size.stdout: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-size  $(EXECUTABLES)
	@echo 'Finished building: $@'
	@echo ' '

BTL_RFID_CHECKIN.list: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objdump -h -S $(EXECUTABLES) > "BTL_RFID_CHECKIN.list"
	@echo 'Finished building: $@'
	@echo ' '

BTL_RFID_CHECKIN.hex: $(EXECUTABLES) makefile objects.list $(OPTIONAL_TOOL_DEPS)
	arm-none-eabi-objcopy  -O ihex $(EXECUTABLES) "BTL_RFID_CHECKIN.hex"
	@echo 'Finished building: $@'
	@echo ' '

# Other Targets
clean:
	-$(RM) BTL_RFID_CHECKIN.elf BTL_RFID_CHECKIN.hex BTL_RFID_CHECKIN.list BTL_RFID_CHECKIN.map default.size.stdout
	-@echo ' '

secondary-outputs: $(SIZE_OUTPUT) $(OBJDUMP_LIST) $(OBJCOPY_HEX)

fail-specified-linker-script-missing:
	@echo 'Error: Cannot find the specified linker script. Check the linker settings in the build configuration.'
	@exit 2

warn-no-linker-script-specified:
	@echo 'Warning: No linker script specified. Check the linker settings in the build configuration.'

.PHONY: all clean dependents main-build fail-specified-linker-script-missing warn-no-linker-script-specified

-include ../makefile.targets
