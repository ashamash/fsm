CC = gcc
CFLAGS = -Wall -g

fsm : fsm.o
	$(CC) -o fsm fsm.o

fsm.o : fsm.c
	$(CC) $(CFLAGS) -c fsm.c

test : fsm
	tests/run_tests.sh

clean :
	rm -f fsm fsm.o

.PHONY : test clean
