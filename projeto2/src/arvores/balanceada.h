#ifndef BALANCEADA_H
#define BALANCEADA_H
#include "arvore.h"

/* Detalhes internos compartilhados pela AVL e pela rubro-negra.
 * Cada TAD escolhe como corrigir o ramo após uma inserção. */
typedef struct ramo {
    ITEM *item;
    struct ramo *esq, *dir;
    int altura;
    bool vermelho;
} Ramo;

typedef struct {
    Ramo *raiz;
    ArvoreComparar comparar;
    ArvoreMetricas medidas;
} Balanceada;

typedef Ramo *(*Ajustar)(Ramo *, ArvoreMetricas *);
int altura(const Ramo *no);
Ramo *girar_esquerda(Ramo *no, ArvoreMetricas *m);
Ramo *girar_direita(Ramo *no, ArvoreMetricas *m);
bool balanceada_inserir(Balanceada *b, const char *chave, uint64_t pos, Ajustar ajustar);
const ITEM *balanceada_buscar(Balanceada *b, const char *chave);
void liberar_ramo(Ramo *no);
bool gravar_ramo(const Ramo *no, Fluxo *f, bool rb);
bool balanceada_restaurar(Balanceada *b, Fluxo *f, uint64_t tamanho, bool rb);
bool balanceada_valida(const Balanceada *b, bool rb);
#endif
