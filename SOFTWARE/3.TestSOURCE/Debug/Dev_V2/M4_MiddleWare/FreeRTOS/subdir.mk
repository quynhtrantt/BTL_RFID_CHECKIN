################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Dev_V2/M4_MiddleWare/FreeRTOS/croutine.c \
../Dev_V2/M4_MiddleWare/FreeRTOS/event_groups.c \
../Dev_V2/M4_MiddleWare/FreeRTOS/list.c \
../Dev_V2/M4_MiddleWare/FreeRTOS/queue.c \
../Dev_V2/M4_MiddleWare/FreeRTOS/stream_buffer.c \
../Dev_V2/M4_MiddleWare/FreeRTOS/tasks.c \
../Dev_V2/M4_MiddleWare/FreeRTOS/timers.c 

OBJS += \
./Dev_V2/M4_MiddleWare/FreeRTOS/croutine.o \
./Dev_V2/M4_MiddleWare/FreeRTOS/event_groups.o \
./Dev_V2/M4_MiddleWare/FreeRTOS/list.o \
./Dev_V2/M4_MiddleWare/FreeRTOS/queue.o \
./Dev_V2/M4_MiddleWare/FreeRTOS/stream_buffer.o \
./Dev_V2/M4_MiddleWare/FreeRTOS/tasks.o \
./Dev_V2/M4_MiddleWare/FreeRTOS/timers.o 

C_DEPS += \
./Dev_V2/M4_MiddleWare/FreeRTOS/croutine.d \
./Dev_V2/M4_MiddleWare/FreeRTOS/event_groups.d \
./Dev_V2/M4_MiddleWare/FreeRTOS/list.d \
./Dev_V2/M4_MiddleWare/FreeRTOS/queue.d \
./Dev_V2/M4_MiddleWare/FreeRTOS/stream_buffer.d \
./Dev_V2/M4_MiddleWare/FreeRTOS/tasks.d \
./Dev_V2/M4_MiddleWare/FreeRTOS/timers.d 


# Each subdirectory must supply rules for building sources it contributes
Dev_V2/M4_MiddleWare/FreeRTOS/%.o Dev_V2/M4_MiddleWare/FreeRTOS/%.su Dev_V2/M4_MiddleWare/FreeRTOS/%.cyclo: ../Dev_V2/M4_MiddleWare/FreeRTOS/%.c Dev_V2/M4_MiddleWare/FreeRTOS/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare/FreeRTOS/portable" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare/FreeRTOS/include" -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M0_APP" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M1_Sys" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M2_BSP" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M3_DRIVER" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M5_test" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M0_APP/app_button" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M0_APP/app_clock" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare/FreeRTOS" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare/thirdparty" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Dev_V2-2f-M4_MiddleWare-2f-FreeRTOS

clean-Dev_V2-2f-M4_MiddleWare-2f-FreeRTOS:
	-$(RM) ./Dev_V2/M4_MiddleWare/FreeRTOS/croutine.cyclo ./Dev_V2/M4_MiddleWare/FreeRTOS/croutine.d ./Dev_V2/M4_MiddleWare/FreeRTOS/croutine.o ./Dev_V2/M4_MiddleWare/FreeRTOS/croutine.su ./Dev_V2/M4_MiddleWare/FreeRTOS/event_groups.cyclo ./Dev_V2/M4_MiddleWare/FreeRTOS/event_groups.d ./Dev_V2/M4_MiddleWare/FreeRTOS/event_groups.o ./Dev_V2/M4_MiddleWare/FreeRTOS/event_groups.su ./Dev_V2/M4_MiddleWare/FreeRTOS/list.cyclo ./Dev_V2/M4_MiddleWare/FreeRTOS/list.d ./Dev_V2/M4_MiddleWare/FreeRTOS/list.o ./Dev_V2/M4_MiddleWare/FreeRTOS/list.su ./Dev_V2/M4_MiddleWare/FreeRTOS/queue.cyclo ./Dev_V2/M4_MiddleWare/FreeRTOS/queue.d ./Dev_V2/M4_MiddleWare/FreeRTOS/queue.o ./Dev_V2/M4_MiddleWare/FreeRTOS/queue.su ./Dev_V2/M4_MiddleWare/FreeRTOS/stream_buffer.cyclo ./Dev_V2/M4_MiddleWare/FreeRTOS/stream_buffer.d ./Dev_V2/M4_MiddleWare/FreeRTOS/stream_buffer.o ./Dev_V2/M4_MiddleWare/FreeRTOS/stream_buffer.su ./Dev_V2/M4_MiddleWare/FreeRTOS/tasks.cyclo ./Dev_V2/M4_MiddleWare/FreeRTOS/tasks.d ./Dev_V2/M4_MiddleWare/FreeRTOS/tasks.o ./Dev_V2/M4_MiddleWare/FreeRTOS/tasks.su ./Dev_V2/M4_MiddleWare/FreeRTOS/timers.cyclo ./Dev_V2/M4_MiddleWare/FreeRTOS/timers.d ./Dev_V2/M4_MiddleWare/FreeRTOS/timers.o ./Dev_V2/M4_MiddleWare/FreeRTOS/timers.su

.PHONY: clean-Dev_V2-2f-M4_MiddleWare-2f-FreeRTOS

