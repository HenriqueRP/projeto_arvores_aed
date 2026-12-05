#ifndef BUSCA_H
#define BUSCA_H
#include "indice.h"

typedef struct {
    uint64_t consultas, registros;
    double busca, leitura, escrita;
} MedidasBusca;

double agora_ms(void);
bool buscar(Indice *idx, FILE *consultas, FILE *saida, MedidasBusca *m);
#endif
