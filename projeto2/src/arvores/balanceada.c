#include "balanceada.h"
#include <stdlib.h>

/* Uma folha tem altura zero porque seus filhos vazios têm altura -1. */
int altura(const Ramo *no) {
    return no ? no->altura : -1;
}

/* Os filhos já estão atualizados quando voltamos da inserção. */
static void atualizar(Ramo *no) {
    int e = altura(no->esq), d = altura(no->dir);
    no->altura = 1 + (e > d ? e : d);
}

/* O filho direito sobe. Seu ramo esquerdo cabe entre as duas chaves
 * e passa para a direita do antigo pai. Atualizamos primeiro quem desceu. */
Ramo *girar_esquerda(Ramo *no, ArvoreMetricas *m) {
    Ramo *topo = no->dir;
    no->dir = topo->esq;
    topo->esq = no;
    atualizar(no);
    atualizar(topo);
    m->rotacoes++;
    return topo;
}

/* Movimento simétrico. Duas chamadas contam como duas rotações. */
Ramo *girar_direita(Ramo *no, ArvoreMetricas *m) {
    Ramo *topo = no->esq;
    no->esq = topo->dir;
    topo->dir = no;
    atualizar(no);
    atualizar(topo);
    m->rotacoes++;
    return topo;
}

/* Só uma chave nova pode mudar a forma da árvore. Na volta, cada pai
 * recebe a nova raiz do ramo corrigido pelo TAD. */
static bool inserir(Balanceada *b, Ramo **ramo, const char *chave,
                    uint64_t pos, Ajustar ajustar) {
    Ramo *no = *ramo;
    if (!no) {
        no = calloc(1, sizeof *no);
        if (!no) return false;
        no->item = item_criar(chave, pos);
        if (!no->item) {
            free(no);
            return false;
        }
        no->vermelho = true; /* Cor inicial, usada apenas pela rubro-negra. */
        *ramo = no;
        b->medidas.chaves_distintas++;
        return true;
    }
    int ordem = b->comparar(chave, item_chave(no->item));
    b->medidas.comparacoes_insercao++;
    if (!ordem) return item_adicionar_offset(no->item, pos);
    uint64_t antes = b->medidas.chaves_distintas;
    Ramo **filho = ordem < 0 ? &no->esq : &no->dir;
    if (!inserir(b, filho, chave, pos, ajustar)) return false;
    if (antes != b->medidas.chaves_distintas) {
        atualizar(no);
        *ramo = ajustar(no, &b->medidas);
    }
    return true;
}

/* A altura final só é conhecida depois de corrigir a raiz. */
bool balanceada_inserir(Balanceada *b, const char *chave, uint64_t pos, Ajustar ajustar) {
    if (!chave || !inserir(b, &b->raiz, chave, pos, ajustar)) return false;
    b->medidas.registros_indexados++;
    b->medidas.altura = altura(b->raiz);
    return true;
}

/* Uma comparação por nó visitado, como na ABB. */
const ITEM *balanceada_buscar(Balanceada *b, const char *chave) {
    Ramo *no = b->raiz;
    while (no && chave) {
        int ordem = b->comparar(chave, item_chave(no->item));
        b->medidas.comparacoes_busca++;
        if (!ordem) return no->item;
        no = ordem < 0 ? no->esq : no->dir;
    }
    return NULL;
}

/* Liberar os filhos primeiro também funciona numa leitura interrompida. */
void liberar_ramo(Ramo *no) {
    if (!no) return;
    liberar_ramo(no->esq);
    liberar_ramo(no->dir);
    item_apagar(&no->item);
    free(no);
}

/* Aproveitamos a ordem e os marcadores da ABB. O campo reservado
 * guarda a altura na AVL ou a cor na rubro-negra (1 = vermelho). */
bool gravar_ramo(const Ramo *no, Fluxo *f, bool rb) {
    if (!no) return escrever_numero(f, 0);
    return gravar_item(f, no->item, rb ? no->vermelho : no->altura) &&
           gravar_ramo(no->esq, f, rb) && gravar_ramo(no->dir, f, rb);
}

/* Uma rubro-negra com menos de 2^64 nós tem altura máxima de 128.
 * A AVL tem limite menor. A barreira protege a pilha de índices danificados. */
static bool restaurar(Balanceada *b, Ramo **ramo, Fluxo *f, uint64_t tamanho,
                      bool rb, int nivel) {
    uint64_t marca, dado;
    if (!ler_numero(f, &marca) || marca > 1) return false;
    if (!marca) return true;
    if (nivel > 128 || !ler_numero(f, &dado) || dado > (rb ? 1u : 128u))
        return false;
    Ramo *no = calloc(1, sizeof *no);
    if (!no) return false;
    *ramo = no;
    no->item = ler_item(f, tamanho);
    if (!no->item) return false;
    b->medidas.chaves_distintas++;
    b->medidas.registros_indexados += item_quantidade_offsets(no->item);
    if (!restaurar(b, &no->esq, f, tamanho, rb, nivel + 1) ||
        !restaurar(b, &no->dir, f, tamanho, rb, nivel + 1)) return false;
    atualizar(no);
    if (rb) no->vermelho = dado;
    return rb || dado == (uint64_t)no->altura;
}

/* Em ordem, cada chave precisa superar a anterior. Na volta contamos
 * os nós pretos de cada caminho. -1 sinaliza uma regra violada. */
static int validar(const Ramo *no, ArvoreComparar comparar, bool rb,
                   const char **anterior) {
    if (!no) return 0;
    int e = validar(no->esq, comparar, rb, anterior);
    const char *chave = item_chave(no->item);
    if (e < 0 || (*anterior && comparar(*anterior, chave) >= 0)) return -1;
    *anterior = chave;
    int d = validar(no->dir, comparar, rb, anterior);
    int he = altura(no->esq), hd = altura(no->dir);
    if (d < 0 || no->altura != 1 + (he > hd ? he : hd)) return -1;
    if (!rb) return abs(he - hd) <= 1 ? 0 : -1;
    if (e != d || (no->dir && no->dir->vermelho)) return -1;
    if (no->vermelho && no->esq && no->esq->vermelho) return -1;
    return e + !no->vermelho;
}

/* A raiz preta é a única regra de cor que depende de onde o percurso começa. */
bool balanceada_valida(const Balanceada *b, bool rb) {
    const char *anterior = NULL;
    if (rb && b->raiz && b->raiz->vermelho) return false;
    return validar(b->raiz, b->comparar, rb, &anterior) >= 0;
}

/* A validação pertence ao carregamento. Seus custos ficam fora das
 * comparações e do tempo de busca. */
bool balanceada_restaurar(Balanceada *b, Fluxo *f, uint64_t tamanho, bool rb) {
    if (b->raiz || !restaurar(b, &b->raiz, f, tamanho, rb, 0)) return false;
    b->medidas.altura = altura(b->raiz);
    return balanceada_valida(b, rb);
}
