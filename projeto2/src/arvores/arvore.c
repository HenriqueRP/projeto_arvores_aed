#include "abb.h"
#include <stdlib.h>

/* O restante do programa usa ARVORE. Por enquanto, só a ABB atende
 * ao contrato. Cada novo TAD poderá ser integrado aqui. */
struct arvore_ {
    ABB *abb;
};

/* Recusamos tipos ainda indisponíveis para que as métricas sempre
 * correspondam à árvore que o usuário escolheu. */
ARVORE *arvore_criar(ArvoreTipo tipo, ArvoreComparar comparar) {
    if (tipo != ARVORE_ABB || !comparar) return NULL;
    ARVORE *arvore = malloc(sizeof *arvore);
    if (!arvore) return NULL;
    arvore->abb = abb_criar(comparar);
    if (!arvore->abb) {
        free(arvore);
        return NULL;
    }
    return arvore;
}

/* O TAD decide se precisa criar um nó ou aproveitar um já existente. */
bool arvore_inserir(ARVORE *arvore, const char *chave, uint64_t offset) {
    return arvore && abb_adicionar(arvore->abb, chave, offset);
}

/* O chamador pode consultar os offsets enquanto a árvore existir. */
const ITEM *arvore_buscar(ARVORE *arvore, const char *chave) {
    return arvore ? abb_buscar(arvore->abb, chave) : NULL;
}

/* Os contadores ficam no TAD, onde cada operação de fato acontece. */
bool arvore_metricas(const ARVORE *arvore, ArvoreMetricas *destino) {
    return arvore && abb_metricas(arvore->abb, destino);
}

/* A ABB cuida dos itens. Aqui liberamos também a estrutura externa. */
void arvore_apagar(ARVORE **arvore) {
    if (!arvore || !*arvore) return;
    abb_apagar(&(*arvore)->abb);
    free(*arvore);
    *arvore = NULL;
}

/* O TAD conhece os filhos e sabe como preservar a forma da árvore. */
bool arvore_salvar(const ARVORE *a, Fluxo *f) {
    return abb_salvar(a->abb, f);
}

/* Recebe uma árvore recém-criada com o comparador da coluna. */
bool arvore_restaurar(ARVORE *a, Fluxo *f, uint64_t tamanho) {
    return abb_restaurar(a->abb, f, tamanho);
}
