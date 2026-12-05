#ifndef INDICE_H
#define INDICE_H
#include "leitor.h"

typedef struct {
    LEITOR *leitor;
    ARVORE *arvore;
    char *coluna;
    struct stat original;
} Indice;

bool indice_salvar(FILE *arquivo, const char *base, const Indice *idx);
bool indice_carregar(FILE *arquivo, const char *base, const char *csv, Indice *idx);
bool indice_atual(const Indice *idx);
void indice_fechar(Indice *idx);
#endif
