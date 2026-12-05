FONTES = \
	src/main/main.c \
	src/main/config.c \
	src/main/report.c \
	src/reader/reader.c \
	src/reader/reader_nasa.c \
	src/reader/reader_ancine.c \
	src/query/query.c \
	src/search/search.c \
	src/writer/writer.c \
	src/eds/estrutura/estrutura.c \
	src/eds/estrutura/abb.c \
	src/eds/estrutura/avl.c \
	src/eds/estrutura/rubro_negra.c \
	src/eds/tad_item/item.c \
	src/eds/tad_item_nasa/item_nasa.c \
	src/eds/tad_item_ancine/item_ancine.c

INCLUDES = \
	-Isrc/main \
	-Isrc/reader \
	-Isrc/query \
	-Isrc/search \
	-Isrc/writer \
	-Isrc/eds/estrutura \
	-Isrc/eds/tad_item \
	-Isrc/eds/tad_item_nasa \
	-Isrc/eds/tad_item_ancine

all: trabalho

trabalho: $(FONTES)
	gcc $(FONTES) $(INCLUDES) -o trabalho -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -O2 -lm

clean:
	rm -f trabalho

.PHONY: all clean
