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

/* O arquivo segue a ordem raiz, esquerda, direita. Cada posição
 * recebe 0 (vazia) ou 1 (nó). Esses marcadores preservam até o lado
 * de um filho único. O segundo número reserva os dados de balanceamento. */
static bool gravar_no(Fluxo *f, const NO *no) {
    if (!no) return escrever_numero(f, 0);
    size_t n = item_quantidade_offsets(no->item);
    if (!escrever_numero(f, 1) || !escrever_numero(f, 0) ||
        !escrever_texto(f, item_chave(no->item)) ||
        !escrever_numero(f, n)) return false;
    for (size_t i = 0; i < n; i++) {
        uint64_t pos;
        if (!item_offset(no->item, i, &pos) || !escrever_numero(f, pos))
            return false;
    }
    return true;
}

/* Quando terminamos um ramo, subimos até encontrar um lado direito
 * pendente. A mesma caminhada orienta a gravação e a leitura. */
static NO **proximo_ramo(NO **ramo, NO **pai, int64_t *nivel) {
    if (*ramo) {
        *pai = *ramo;
        (*nivel)++;
        return &(*pai)->esq;
    }
    while (*pai) {
        if (ramo == &(*pai)->esq) return &(*pai)->dir;
        NO *filho = *pai;
        *pai = filho->pai;
        (*nivel)--;
        if (*pai) ramo = (*pai)->esq == filho ? &(*pai)->esq : &(*pai)->dir;
    }
    return NULL;
}

/* A raiz local permite percorrer a árvore sem alterar suas ligações. */
bool abb_salvar(const ABB *abb, Fluxo *f) {
    NO *raiz = abb->raiz, *pai = NULL;
    int64_t nivel = 0;
    for (NO **ramo = &raiz; ramo; ramo = proximo_ramo(ramo, &pai, &nivel)) {
        if (!gravar_no(f, *ramo)) return false;
    }
    return true;
}

/* O CSV foi lido em ordem. Para a mesma chave, cada posição deve
 * avançar e continuar dentro do arquivo. */
static ITEM *ler_item(Fluxo *f, uint64_t tamanho) {
    uint64_t n, anterior = 0;
    char *chave = ler_texto(f);
    ITEM *item = NULL;
    if (chave && ler_numero(f, &n) && n <= tamanho) {
        for (uint64_t i = 0; i < n; i++) {
            uint64_t pos;
            if (!ler_numero(f, &pos) || pos <= anterior || pos >= tamanho) {
                item_apagar(&item);
                break;
            }
            if (!i) item = item_criar(chave, pos);
            else if (!item_adicionar_offset(item, pos)) item_apagar(&item);
            if (!item) break;
            anterior = pos;
        }
    }
    free(chave);
    return item;
}

/* Ligamos cada nó diretamente na posição indicada pelo arquivo.
 * Em caso de erro o chamador descarta a árvore parcial com abb_apagar. */
bool abb_restaurar(ABB *abb, Fluxo *f, uint64_t tamanho_csv) {
    if (abb->raiz) return false;
    NO *pai = NULL;
    int64_t nivel = 0;
    NO **ramo = &abb->raiz;
    while (ramo) {
        uint64_t presente, reservado;
        if (!ler_numero(f, &presente) || presente > 1) return false;
        if (presente) {
            if (!ler_numero(f, &reservado) || reservado) return false;
            NO *no = calloc(1, sizeof *no);
            if (!no) return false;
            *ramo = no;
            no->pai = pai;
            no->item = ler_item(f, tamanho_csv);
            if (!no->item) return false;
            abb->medidas.chaves_distintas++;
            abb->medidas.registros_indexados += item_quantidade_offsets(no->item);
            if (nivel > abb->medidas.altura) abb->medidas.altura = nivel;
        }
        ramo = proximo_ramo(ramo, &pai, &nivel);
    }
    return true;
}
