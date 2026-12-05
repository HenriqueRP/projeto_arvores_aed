CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -D_POSIX_C_SOURCE=200809L -D_FILE_OFFSET_BITS=64
CPPFLAGS += -Isrc -Isrc/arvores -Isrc/leitores

# As implementações das árvores entram aqui conforme forem adaptadas.
FONTES = src/item.c src/leitores/leitor.c src/arvores/abb.c src/arvores/arvore.c
HEADERS = src/item.h src/arvores/arvore.h src/leitores/leitor.h src/arvores/abb.h
TESTES = testes/test_item testes/test_leitor testes/test_abb

.PHONY: all test test-bases clean
all: trabalho

trabalho: src/main.c $(FONTES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(FONTES) $(LDFLAGS) -o $@

$(TESTES): %: %.c $(FONTES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(FONTES) $(LDFLAGS) -o $@

test: $(TESTES)
	./testes/test_item
	./testes/test_leitor
	./testes/test_abb

test-bases: testes/test_leitor testes/test_abb
	./testes/test_leitor --bases
	./testes/test_abb --bases

clean:
	$(RM) trabalho $(TESTES)
