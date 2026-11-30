################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp79410.c \
../Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp_i2c_gpio.c 

OBJS += \
./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp79410.o \
./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp_i2c_gpio.o 

C_DEPS += \
./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp79410.d \
./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp_i2c_gpio.d 


# Each subdirectory must supply rules for building sources it contributes
Dev_V2/M3_DRIVER/DEVICES/driver_mcp/%.o Dev_V2/M3_DRIVER/DEVICES/driver_mcp/%.su Dev_V2/M3_DRIVER/DEVICES/driver_mcp/%.cyclo: ../Dev_V2/M3_DRIVER/DEVICES/driver_mcp/%.c Dev_V2/M3_DRIVER/DEVICES/driver_mcp/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare/FreeRTOS/portable" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare/FreeRTOS/include" -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M0_APP" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M1_Sys" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M2_BSP" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M3_DRIVER" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M5_test" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M0_APP/app_button" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M0_APP/app_clock" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare/FreeRTOS" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare/thirdparty" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Dev_V2-2f-M3_DRIVER-2f-DEVICES-2f-driver_mcp

clean-Dev_V2-2f-M3_DRIVER-2f-DEVICES-2f-driver_mcp:
	-$(RM) ./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp79410.cyclo ./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp79410.d ./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp79410.o ./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp79410.su ./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp_i2c_gpio.cyclo ./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp_i2c_gpio.d ./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp_i2c_gpio.o ./Dev_V2/M3_DRIVER/DEVICES/driver_mcp/driver_mcp_i2c_gpio.su

.PHONY: clean-Dev_V2-2f-M3_DRIVER-2f-DEVICES-2f-driver_mcp

