#include "avl.h"

/* Um fator positivo indica que o lado esquerdo é mais alto. */
static int fator(const Ramo *no) {
    return altura(no->esq) - altura(no->dir);
}

/* Quando o filho pesa para o lado oposto, giramos primeiro o filho.
 * Isso transforma o zigue-zague em um ramo que a rotação do pai corrige. */
static Ramo *ajustar_avl(Ramo *no, ArvoreMetricas *m) {
    int diferenca = fator(no);
    if (diferenca > 1) {
        if (fator(no->esq) < 0) no->esq = girar_esquerda(no->esq, m);
        return girar_direita(no, m);
    }
    if (diferenca < -1) {
        if (fator(no->dir) > 0) no->dir = girar_direita(no->dir, m);
        return girar_esquerda(no, m);
    }
    return no;
}

/* Na volta da inserção, revisamos o equilíbrio até chegar à raiz. */
bool avl_adicionar(AVL *avl, const char *chave, uint64_t offset) {
    return balanceada_inserir(&avl->base, chave, offset, ajustar_avl);
}
