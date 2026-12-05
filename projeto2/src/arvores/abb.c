#include <stdlib.h>
#include <stdbool.h>
#include "abb.h"
#include "item.h"

typedef struct no_ NO;

struct no_ {
    NO *pai, *esq, *dir;
    ITEM *item;
};

struct abb_ {
    NO *raiz;
    ArvoreComparar comparar;
    ArvoreMetricas medidas;
};

/* Contamos a altura em arestas. A primeira inserção leva a altura a zero. */
ABB *abb_criar(ArvoreComparar comparar) {
    if (!comparar) return NULL;
    ABB *abb = calloc(1, sizeof *abb);
    if (abb) {
        abb->comparar = comparar;
        abb->medidas.altura = -1;
    }
    return abb;
}

/* Descemos uma única vez. A posição aponta para a raiz ou para o
 * filho que estamos examinando. Se estiver vazia, o novo nó entra ali. */
bool abb_adicionar(ABB *abb, const char *chave, uint64_t offset) {
    if (!abb || !chave) return false;
    NO **posicao = &abb->raiz;
    NO *pai = NULL;
    int64_t profundidade = 0;
    while (*posicao) {
        pai = *posicao;
        int ordem = abb->comparar(chave, item_chave(pai->item));
        abb->medidas.comparacoes_insercao++;
        if (ordem == 0) {
            /* Mais um registro com esta chave. A altura e o número
             * de nós continuam iguais. */
            if (!item_adicionar_offset(pai->item, offset)) return false;
            abb->medidas.registros_indexados++;
            return true;
        }
        posicao = ordem < 0 ? &pai->esq : &pai->dir;
        profundidade++;
    }

    NO *novo = calloc(1, sizeof *novo);
    if (!novo) return false;
    novo->item = item_criar(chave, offset);
    if (!novo->item) {
        free(novo);
        return false;
    }
    novo->pai = pai;
    *posicao = novo;
    abb->medidas.chaves_distintas++;
    abb->medidas.registros_indexados++;
    if (profundidade > abb->medidas.altura) {
        abb->medidas.altura = profundidade;
    }
    return true;
}

/* Cada nó visitado custa uma comparação, inclusive em buscas sem
 * resultado. O item encontrado continua pertencendo à árvore. */
const ITEM *abb_buscar(ABB *abb, const char *chave) {
    if (!abb || !chave) return NULL;
    NO *atual = abb->raiz;
    while (atual) {
        int ordem = abb->comparar(chave, item_chave(atual->item));
        abb->medidas.comparacoes_busca++;
        if (ordem == 0) return atual->item;
        atual = ordem < 0 ? atual->esq : atual->dir;
    }
    return NULL;
}

/* A cópia permite guardar as medidas mesmo depois de liberar a ABB. */
bool abb_metricas(const ABB *abb, ArvoreMetricas *destino) {
    if (!abb || !destino) return false;
    *destino = abb->medidas;
    return true;
}

/* O tamanho conta nós. Um nó pode representar milhares de linhas. */
uint64_t abb_tamanho(const ABB *abb) {
    return abb ? abb->medidas.chaves_distintas : 0;
}

/* A menor chave de uma subárvore fica na ponta esquerda. */
static NO *menor(NO *no) {
    while (no && no->esq) no = no->esq;
    return no;
}

/* Depois de visitar um nó, seguimos à direita ou subimos até o
 * primeiro pai que ainda não visitamos. Usar o pai evita recursão
 * mesmo quando a entrada ordenada forma um único ramo comprido. */
bool abb_em_ordem(const ABB *abb, ABBVisitar visitar, void *contexto) {
    if (!abb || !visitar) return false;
    NO *no = menor(abb->raiz);
    while (no) {
        if (!visitar(no->item, contexto)) return false;
        if (no->dir) {
            no = menor(no->dir);
        } else {
            while (no->pai && no == no->pai->dir) no = no->pai;
            no = no->pai;
        }
    }
    return true;
}

/* Soltamos cada ramo ao descer. Na volta, o ponteiro nulo indica
 * que aquele lado já foi liberado. O pai é sempre liberado por último. */
void abb_apagar(ABB **abb) {
    if (!abb || !*abb) return;
    NO *no = (*abb)->raiz;
    while (no) {
        if (no->esq || no->dir) {
            NO **ramo = no->esq ? &no->esq : &no->dir;
            no = *ramo;
            *ramo = NULL;
        } else {
            NO *pai = no->pai;
            item_apagar(&no->item);
            free(no);
            no = pai;
        }
    }
    free(*abb);
    *abb = NULL;
}
