################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../source/MKL25Z4_project_sun_tracker.c \
../source/ldr.c \
../source/mtb.c \
../source/semihost_hardfault.c \
../source/servo.c \
../source/systick.c 

C_DEPS += \
./source/MKL25Z4_project_sun_tracker.d \
./source/ldr.d \
./source/mtb.d \
./source/semihost_hardfault.d \
./source/servo.d \
./source/systick.d 

OBJS += \
./source/MKL25Z4_project_sun_tracker.o \
./source/ldr.o \
./source/mtb.o \
./source/semihost_hardfault.o \
./source/servo.o \
./source/systick.o 


# Each subdirectory must supply rules for building sources it contributes
source/%.o: ../source/%.c source/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: MCU C Compiler'
	arm-none-eabi-gcc -DCPU_MKL25Z128VLK4 -DCPU_MKL25Z128VLK4_cm0plus -DSDK_OS_BAREMETAL -DFSL_RTOS_BM -DSDK_DEBUGCONSOLE=1 -DCR_INTEGER_PRINTF -DPRINTF_FLOAT_ENABLE=0 -D__MCUXPRESSO -D__USE_CMSIS -DDEBUG -D__REDLIB__ -I"C:\Users\user\Documents\MCUXpressoIDE_25.6.136\workspace\MKL25Z4_project_sun_tracker\board" -I"C:\Users\user\Documents\MCUXpressoIDE_25.6.136\workspace\MKL25Z4_project_sun_tracker\source" -I"C:\Users\user\Documents\MCUXpressoIDE_25.6.136\workspace\MKL25Z4_project_sun_tracker" -I"C:\Users\user\Documents\MCUXpressoIDE_25.6.136\workspace\MKL25Z4_project_sun_tracker\drivers" -I"C:\Users\user\Documents\MCUXpressoIDE_25.6.136\workspace\MKL25Z4_project_sun_tracker\startup" -I"C:\Users\user\Documents\MCUXpressoIDE_25.6.136\workspace\MKL25Z4_project_sun_tracker\utilities" -I"C:\Users\user\Documents\MCUXpressoIDE_25.6.136\workspace\MKL25Z4_project_sun_tracker\CMSIS" -O0 -fno-common -g3 -gdwarf-4 -Wall -c -fmessage-length=0 -fno-builtin -ffunction-sections -fdata-sections -fmerge-constants -fmacro-prefix-map="$(<D)/"= -mcpu=cortex-m0plus -mthumb -D__REDLIB__ -fstack-usage -specs=redlib.specs -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.o)" -MT"$(@:%.o=%.d)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


clean: clean-source

clean-source:
	-$(RM) ./source/MKL25Z4_project_sun_tracker.d ./source/MKL25Z4_project_sun_tracker.o ./source/ldr.d ./source/ldr.o ./source/mtb.d ./source/mtb.o ./source/semihost_hardfault.d ./source/semihost_hardfault.o ./source/servo.d ./source/servo.o ./source/systick.d ./source/systick.o

.PHONY: clean-source

