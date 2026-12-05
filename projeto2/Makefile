CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic

.PHONY: all test clean
all: trabalho

# Os TADs originais entram na compilação conforme forem adaptados.
trabalho: main.c item.c item.h
	$(CC) $(CPPFLAGS) $(CFLAGS) main.c item.c $(LDFLAGS) -o $@

testes/test_item: testes/test_item.c item.c item.h arvore.h
	$(CC) $(CPPFLAGS) $(CFLAGS) -I. testes/test_item.c item.c $(LDFLAGS) -o $@

test: testes/test_item
	./testes/test_item

clean:
	$(RM) trabalho testes/test_item
