################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Dev/M4_MiddleWare/FreeRTOS/croutine.c \
../Dev/M4_MiddleWare/FreeRTOS/event_groups.c \
../Dev/M4_MiddleWare/FreeRTOS/list.c \
../Dev/M4_MiddleWare/FreeRTOS/queue.c \
../Dev/M4_MiddleWare/FreeRTOS/stream_buffer.c \
../Dev/M4_MiddleWare/FreeRTOS/tasks.c \
../Dev/M4_MiddleWare/FreeRTOS/timers.c 

OBJS += \
./Dev/M4_MiddleWare/FreeRTOS/croutine.o \
./Dev/M4_MiddleWare/FreeRTOS/event_groups.o \
./Dev/M4_MiddleWare/FreeRTOS/list.o \
./Dev/M4_MiddleWare/FreeRTOS/queue.o \
./Dev/M4_MiddleWare/FreeRTOS/stream_buffer.o \
./Dev/M4_MiddleWare/FreeRTOS/tasks.o \
./Dev/M4_MiddleWare/FreeRTOS/timers.o 

C_DEPS += \
./Dev/M4_MiddleWare/FreeRTOS/croutine.d \
./Dev/M4_MiddleWare/FreeRTOS/event_groups.d \
./Dev/M4_MiddleWare/FreeRTOS/list.d \
./Dev/M4_MiddleWare/FreeRTOS/queue.d \
./Dev/M4_MiddleWare/FreeRTOS/stream_buffer.d \
./Dev/M4_MiddleWare/FreeRTOS/tasks.d \
./Dev/M4_MiddleWare/FreeRTOS/timers.d 


# Each subdirectory must supply rules for building sources it contributes
Dev/M4_MiddleWare/FreeRTOS/%.o Dev/M4_MiddleWare/FreeRTOS/%.su Dev/M4_MiddleWare/FreeRTOS/%.cyclo: ../Dev/M4_MiddleWare/FreeRTOS/%.c Dev/M4_MiddleWare/FreeRTOS/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -IC:/Users/Quynh/STM32Cube/Repository/STM32Cube_FW_F1_V1.8.7/Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -IC:/Users/Quynh/STM32Cube/Repository/STM32Cube_FW_F1_V1.8.7/Drivers/STM32F1xx_HAL_Driver/Inc -IC:/Users/Quynh/STM32Cube/Repository/STM32Cube_FW_F1_V1.8.7/Drivers/CMSIS/Device/ST/STM32F1xx/Include -IC:/Users/Quynh/STM32Cube/Repository/STM32Cube_FW_F1_V1.8.7/Drivers/CMSIS/Include -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M0_APP/app_lcd" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M0_APP/app_rfid" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M2_BSP/bsp_button" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M2_BSP/bsp_lcd" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M2_BSP/bsp_led" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M2_BSP/bsp_rfid" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M3_DRIVER/COMPONENT" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M3_DRIVER/COMPONENT/driver_gpio" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M2_BSP" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M2_BSP/bsp_mcp" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M0_APP" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M3_DRIVER/COMPONENT/driver_i2c" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M3_DRIVER/DEVICES/driver_rfid" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M3_DRIVER/DEVICES/driver_lcd" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M3_DRIVER/COMPONENT/driver_spi" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M2_BSP/bsp_keypad" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M0_APP/app_keypad" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M0_APP/app_clock" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M0_APP/app_button" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M2_BSP/bsp_buzzer" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M3_DRIVER/COMPONENT/driver_uart" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M3_DRIVER/DEVICES/driver_pcf8574" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M5_test" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M0_APP/app_system" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M3_DRIVER/DEVICES/driver_mcp" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M0_APP/app_command" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M2_BSP/bsp_uart" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M4_MiddleWare" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M4_MiddleWare/thirdparty" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M1_Sys" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M4_MiddleWare/event" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M4_MiddleWare/FreeRTOS" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M4_MiddleWare/FreeRTOS/include" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M4_MiddleWare/FreeRTOS/portable" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M0_APP/app_control" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/1.SOURCE/Dev/M0_APP/app_doorlock" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Dev-2f-M4_MiddleWare-2f-FreeRTOS

clean-Dev-2f-M4_MiddleWare-2f-FreeRTOS:
	-$(RM) ./Dev/M4_MiddleWare/FreeRTOS/croutine.cyclo ./Dev/M4_MiddleWare/FreeRTOS/croutine.d ./Dev/M4_MiddleWare/FreeRTOS/croutine.o ./Dev/M4_MiddleWare/FreeRTOS/croutine.su ./Dev/M4_MiddleWare/FreeRTOS/event_groups.cyclo ./Dev/M4_MiddleWare/FreeRTOS/event_groups.d ./Dev/M4_MiddleWare/FreeRTOS/event_groups.o ./Dev/M4_MiddleWare/FreeRTOS/event_groups.su ./Dev/M4_MiddleWare/FreeRTOS/list.cyclo ./Dev/M4_MiddleWare/FreeRTOS/list.d ./Dev/M4_MiddleWare/FreeRTOS/list.o ./Dev/M4_MiddleWare/FreeRTOS/list.su ./Dev/M4_MiddleWare/FreeRTOS/queue.cyclo ./Dev/M4_MiddleWare/FreeRTOS/queue.d ./Dev/M4_MiddleWare/FreeRTOS/queue.o ./Dev/M4_MiddleWare/FreeRTOS/queue.su ./Dev/M4_MiddleWare/FreeRTOS/stream_buffer.cyclo ./Dev/M4_MiddleWare/FreeRTOS/stream_buffer.d ./Dev/M4_MiddleWare/FreeRTOS/stream_buffer.o ./Dev/M4_MiddleWare/FreeRTOS/stream_buffer.su ./Dev/M4_MiddleWare/FreeRTOS/tasks.cyclo ./Dev/M4_MiddleWare/FreeRTOS/tasks.d ./Dev/M4_MiddleWare/FreeRTOS/tasks.o ./Dev/M4_MiddleWare/FreeRTOS/tasks.su ./Dev/M4_MiddleWare/FreeRTOS/timers.cyclo ./Dev/M4_MiddleWare/FreeRTOS/timers.d ./Dev/M4_MiddleWare/FreeRTOS/timers.o ./Dev/M4_MiddleWare/FreeRTOS/timers.su

.PHONY: clean-Dev-2f-M4_MiddleWare-2f-FreeRTOS

