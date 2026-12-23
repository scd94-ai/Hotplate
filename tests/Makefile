CC ?= cc
FLAGS = -std=c11 -I../PROJECT -Wall -Wextra -Wpedantic -Werror -O2
.PHONY: test
test:
	mkdir -p ../build
	$(CC) $(FLAGS) $(CFLAGS) test.c ../PROJECT/inputs.c ../PROJECT/ntc.c -o ../build/check
	../build/check
