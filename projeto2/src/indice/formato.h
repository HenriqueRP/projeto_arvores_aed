#ifndef FORMATO_H
#define FORMATO_H
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* A assinatura acompanha os bytes lidos ou escritos. Ajuda a detectar
 * danos acidentais no índice sem reler o CSV. */
typedef struct {
    FILE *arquivo;
    uint64_t assinatura;
} Fluxo;

bool escrever_numero(Fluxo *f, uint64_t valor);
bool ler_numero(Fluxo *f, uint64_t *valor);
bool escrever_texto(Fluxo *f, const char *texto);
char *ler_texto(Fluxo *f);
#endif
