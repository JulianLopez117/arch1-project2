COMMON_OBJECTS  = main.o buzzer.o nextState.o
CPU             = msp430g2553
CFLAGS          = -mmcu=${CPU} -I../../demos/timerLib -I/opt/ti/msp430-gcc/include
ASFLAGS         = -mmcu=${CPU}
LDFLAGS         = -L/opt/ti/msp430-gcc/include

#switch the compiler (for the internal make rules)
CC              = msp430-elf-gcc
AS              = msp430-elf-as

all: led.elf

#additional rules for files
led.elf: ${COMMON_OBJECTS} ../../demos/timerLib/libTimer.a
	${CC} ${CFLAGS} ${LDFLAGS} -o $@ ${COMMON_OBJECTS} ../../demos/timerLib/libTimer.a

nextState.o: nextState.s
	${AS} ${ASFLAGS} -o $@ $<

load: led.elf
	mspdebug tilib "prog $^"

clean:
	rm -f *.o *.elf

main.o: buzzer.h
buzzer.o: buzzer.h
