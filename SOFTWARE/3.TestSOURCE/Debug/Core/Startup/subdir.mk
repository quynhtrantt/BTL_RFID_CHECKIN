################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
S_SRCS += \
../Core/Startup/startup_stm32f103c8tx.s 

OBJS += \
./Core/Startup/startup_stm32f103c8tx.o 

S_DEPS += \
./Core/Startup/startup_stm32f103c8tx.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Startup/%.o: ../Core/Startup/%.s Core/Startup/subdir.mk
	arm-none-eabi-gcc -mcpu=cortex-m3 -g3 -DDEBUG -c -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M0_APP" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M1_Sys" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M2_BSP" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M3_DRIVER" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M5_test" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M0_APP/app_button" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M0_APP/app_clock" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare/FreeRTOS" -I"D:/file bai hoc/LAP TRINH HE THONG NHUNG/SOFTWARE/3.TestSOURCE/Dev_V2/M4_MiddleWare/thirdparty" -x assembler-with-cpp -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@" "$<"

clean: clean-Core-2f-Startup

clean-Core-2f-Startup:
	-$(RM) ./Core/Startup/startup_stm32f103c8tx.d ./Core/Startup/startup_stm32f103c8tx.o

.PHONY: clean-Core-2f-Startup

