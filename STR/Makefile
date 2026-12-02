######################################################################
#  Project Makefile
######################################################################

BINARY		= main
SRCFILES	= main.c rtos/heap_4.c rtos/list.c rtos/port.c rtos/tasks.c rtos/opencm3.c my-common-code/MAX7219.c my-common-code/VRMS.c my-common-code/lcd.c my-common-code/delay.c
LDSCRIPT	= stm32f103c8t6.ld
LDLIBS 		+= -lm

# start: elf bin

include ../../Makefile.incl
include ../Makefile.rtos

######################################################################
#  NOTES:
#
#	1. remove any modules you don't need from SRCFILES
#
#	2. "make clean" will remove *.o etc., but leaves *.elf, *.bin
#
#	3. "make clobber" will "clean" and remove *.elf, *.bin etc.
#
#	4. "make flash" will perform:
#
#	   st-flash write main.bin 0x8000000
#
######################################################################
