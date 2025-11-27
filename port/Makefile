
CPU ?= cortex-m3
FREERTOS_PATH = ../FreeRTOS-Kernel
ARM_CM3 = ../FreeRTOS-Kernel/portable/GCC/ARM_CM3

INC= -I $(FREERTOS_PATH)/include \
		-I ./ \
		-I $(ARM_CM3)
all:
	arm-none-eabi-gcc -mcpu=$(CPU) -mthumb -ggdb -c startup.s -o startup.o $(INC)
	arm-none-eabi-gcc -mcpu=$(CPU) -mthumb -ggdb -c c_startup.c -o c_startup.o $(INC)
	arm-none-eabi-gcc -mcpu=$(CPU) -mthumb -ggdb -c main.c -o main.o $(INC)
	arm-none-eabi-gcc -mcpu=$(CPU) -mthumb -ggdb -c spi.c -o spi.o $(INC)
	arm-none-eabi-gcc -mcpu=$(CPU) -mthumb -ggdb -c lcd.c -o lcd.o $(INC)
	arm-none-eabi-gcc -mcpu=$(CPU) -mthumb -ggdb -c $(FREERTOS_PATH)/tasks.c -o tasks.o $(INC)
	arm-none-eabi-gcc -mcpu=$(CPU) -mthumb -ggdb -c $(FREERTOS_PATH)/list.c -o list.o $(INC)
	arm-none-eabi-gcc -mcpu=$(CPU) -mthumb -ggdb -c $(FREERTOS_PATH)/queue.c -o queue.o $(INC)
	arm-none-eabi-gcc -mcpu=$(CPU) -mthumb -ggdb -c $(FREERTOS_PATH)/timers.c -o timers.o $(INC)
	arm-none-eabi-gcc -mcpu=$(CPU) -mthumb -ggdb -c $(ARM_CM3)/port.c -o port.o $(INC)
	arm-none-eabi-gcc -mcpu=$(CPU) -mthumb -ggdb -c $(FREERTOS_PATH)/portable/MemMang/heap_4.c -o heap_4.o $(INC)
	arm-none-eabi-ld -T link.ld startup.o c_startup.o main.o spi.o lcd.o tasks.o list.o queue.o timers.o port.o heap_4.o -o main.elf -Map=main.map	


# # Flashing with UART
# flash:
# 	arm-none-eabi-objcopy -O binary main.elf main.bin
# 	stm32flash -w main.bin -v -g 0x0 /dev/ttyUSB0	

flash:
	openocd -f interface/stlink.cfg -f target/stm32f1x.cfg \
	-c "program main.elf verify reset exit"

gdb:
	gdb-multiarch main.elf \
	-ex "target extended-remote localhost:3333" \
	-ex "monitor reset halt" \
	-ex "break reset_handler" \
	-ex "break main" \
	-ex "continue"

ocd:
	openocd -f interface/stlink.cfg -f target/stm32f1x.cfg

clean:
	rm -rf *.out *.elf .gdb_history *.lst *.debug *.o
