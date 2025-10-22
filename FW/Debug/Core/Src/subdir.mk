################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (12.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/BME280.c \
../Core/Src/BME280_I2C_Interface.c \
../Core/Src/Hydraulic_System.c \
../Core/Src/Interrupts.c \
../Core/Src/Peltier_Driver.c \
../Core/Src/R_driver.c \
../Core/Src/UART_COM.c \
../Core/Src/Utils.c \
../Core/Src/main.c \
../Core/Src/stm32l4xx_hal_msp.c \
../Core/Src/stm32l4xx_it.c \
../Core/Src/syscalls.c \
../Core/Src/sysmem.c \
../Core/Src/system_stm32l4xx.c 

OBJS += \
./Core/Src/BME280.o \
./Core/Src/BME280_I2C_Interface.o \
./Core/Src/Hydraulic_System.o \
./Core/Src/Interrupts.o \
./Core/Src/Peltier_Driver.o \
./Core/Src/R_driver.o \
./Core/Src/UART_COM.o \
./Core/Src/Utils.o \
./Core/Src/main.o \
./Core/Src/stm32l4xx_hal_msp.o \
./Core/Src/stm32l4xx_it.o \
./Core/Src/syscalls.o \
./Core/Src/sysmem.o \
./Core/Src/system_stm32l4xx.o 

C_DEPS += \
./Core/Src/BME280.d \
./Core/Src/BME280_I2C_Interface.d \
./Core/Src/Hydraulic_System.d \
./Core/Src/Interrupts.d \
./Core/Src/Peltier_Driver.d \
./Core/Src/R_driver.d \
./Core/Src/UART_COM.d \
./Core/Src/Utils.d \
./Core/Src/main.d \
./Core/Src/stm32l4xx_hal_msp.d \
./Core/Src/stm32l4xx_it.d \
./Core/Src/syscalls.d \
./Core/Src/sysmem.d \
./Core/Src/system_stm32l4xx.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/%.o Core/Src/%.su Core/Src/%.cyclo: ../Core/Src/%.c Core/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32L432xx -c -I../Core/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc -I../Drivers/STM32L4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32L4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src

clean-Core-2f-Src:
	-$(RM) ./Core/Src/BME280.cyclo ./Core/Src/BME280.d ./Core/Src/BME280.o ./Core/Src/BME280.su ./Core/Src/BME280_I2C_Interface.cyclo ./Core/Src/BME280_I2C_Interface.d ./Core/Src/BME280_I2C_Interface.o ./Core/Src/BME280_I2C_Interface.su ./Core/Src/Hydraulic_System.cyclo ./Core/Src/Hydraulic_System.d ./Core/Src/Hydraulic_System.o ./Core/Src/Hydraulic_System.su ./Core/Src/Interrupts.cyclo ./Core/Src/Interrupts.d ./Core/Src/Interrupts.o ./Core/Src/Interrupts.su ./Core/Src/Peltier_Driver.cyclo ./Core/Src/Peltier_Driver.d ./Core/Src/Peltier_Driver.o ./Core/Src/Peltier_Driver.su ./Core/Src/R_driver.cyclo ./Core/Src/R_driver.d ./Core/Src/R_driver.o ./Core/Src/R_driver.su ./Core/Src/UART_COM.cyclo ./Core/Src/UART_COM.d ./Core/Src/UART_COM.o ./Core/Src/UART_COM.su ./Core/Src/Utils.cyclo ./Core/Src/Utils.d ./Core/Src/Utils.o ./Core/Src/Utils.su ./Core/Src/main.cyclo ./Core/Src/main.d ./Core/Src/main.o ./Core/Src/main.su ./Core/Src/stm32l4xx_hal_msp.cyclo ./Core/Src/stm32l4xx_hal_msp.d ./Core/Src/stm32l4xx_hal_msp.o ./Core/Src/stm32l4xx_hal_msp.su ./Core/Src/stm32l4xx_it.cyclo ./Core/Src/stm32l4xx_it.d ./Core/Src/stm32l4xx_it.o ./Core/Src/stm32l4xx_it.su ./Core/Src/syscalls.cyclo ./Core/Src/syscalls.d ./Core/Src/syscalls.o ./Core/Src/syscalls.su ./Core/Src/sysmem.cyclo ./Core/Src/sysmem.d ./Core/Src/sysmem.o ./Core/Src/sysmem.su ./Core/Src/system_stm32l4xx.cyclo ./Core/Src/system_stm32l4xx.d ./Core/Src/system_stm32l4xx.o ./Core/Src/system_stm32l4xx.su

.PHONY: clean-Core-2f-Src

