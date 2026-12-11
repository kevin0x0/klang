CC = gcc
OPTIMIZE = -O3
ROOT_DIR = $(abspath ../../)/

test : test.c $(ROOT_DIR)src/misc/*.c $(ROOT_DIR)src/parse/*.c $(ROOT_DIR)src/ast/*.c $(ROOT_DIR)src/error/*.c $(ROOT_DIR)src/k/*.c
	$(CC) -o $@ $^ $(OPTIMIZE) -I $(ROOT_DIR) -g -Wall -Wextra -Winline -pedantic -ldl

.PHONY : clean

clean :
	$(RM) test.exe
