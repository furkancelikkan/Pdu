# PC uzerinde birim testleri: make -C firmware/test
CC ?= gcc
CFLAGS ?= -std=c99 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Werror -Wconversion -Wno-sign-conversion -O1 -g -fsanitize=address,undefined
SRC = test_pdu_core.c ../core/pdu_core.c

test: test_pdu_core
	./test_pdu_core

test_pdu_core: $(SRC) ../core/pdu_core.h
	$(CC) $(CFLAGS) -o $@ $(SRC) -lm

clean:
	rm -f test_pdu_core

.PHONY: test clean
