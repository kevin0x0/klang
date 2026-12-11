CC = gcc
OPTIMIZE = -O2
ROOT_DIR = $(abspath ../..)/
MEMORY_CHECK =

test : test.c
	$(CC) -o $@ $^ $(OPTIMIZE) $(MEMORY_CHECK) -I $(ROOT_DIR) -g -Wall -Wextra -Winline -L $(ROOT_DIR)lib/ -Wl,-Bstatic -lklang -Wl,-Bdynamic -DNDEBUG

test.s : test.c
	$(CC) -S -o $@ $^ $(OPTIMIZE) -I $(ROOT_DIR)../ -Wall -Wextra -Winline -pedantic -DNDEBUG

.PHONY : clean

clean :
	$(RM) test.exe
