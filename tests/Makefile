CC ?= cc
FLAGS = -std=c11 -I../PROJECT -Wall -Wextra -Wpedantic -Werror -O2
.PHONY: test
test:
	mkdir -p ../build
	$(CC) $(FLAGS) $(CFLAGS) test.c ../PROJECT/inputs.c ../PROJECT/ntc.c -o ../build/check
	../build/check
	$(CC) $(FLAGS) $(CFLAGS) -I../model test_control.c ../model/control.c -o ../build/control
	../build/control
	$(CC) $(FLAGS) $(CFLAGS) -Ifakes -DPA0_PROBE=0 test_board.c ../PROJECT/*.c -o ../build/board
	../build/board
