CC = gcc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -D_POSIX_C_SOURCE=200809L -D_FILE_OFFSET_BITS=64
CPPFLAGS += -Isrc -Isrc/arvores -Isrc/leitores -Isrc/indice -Isrc/busca

# As implementações das árvores entram aqui conforme forem adaptadas.
FONTES = src/item.c src/leitores/leitor.c src/arvores/abb.c src/arvores/arvore.c
FONTES += src/arvores/balanceada.c src/arvores/avl.c src/arvores/red_black.c
FONTES += src/indice/formato.c src/indice/indice.c src/busca/busca.c
HEADERS = src/item.h src/arvores/arvore.h src/leitores/leitor.h src/arvores/abb.h
HEADERS += src/arvores/balanceada.h src/arvores/avl.h src/arvores/red_black.h
HEADERS += src/indice/formato.h src/indice/indice.h src/busca/busca.h
TESTES = testes/test_item testes/test_leitor testes/test_abb testes/test_balanceadas

.PHONY: all test test-bases clean
all: trabalho

trabalho: src/main.c $(FONTES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(FONTES) $(LDFLAGS) -o $@

$(TESTES): %: %.c $(FONTES) $(HEADERS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(FONTES) $(LDFLAGS) -o $@

test: trabalho $(TESTES)
	./testes/test_item
	./testes/test_leitor
	./testes/test_abb
	./testes/test_balanceadas
	python3 testes/test_indice.py

test-bases: trabalho testes/test_leitor testes/test_abb
	./testes/test_leitor --bases
	./testes/test_abb --bases
	python3 testes/test_indice.py --bases

clean:
	$(RM) trabalho $(TESTES)
