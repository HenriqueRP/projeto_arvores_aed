#include "red_black.h"

/* Um filho vazio é preto pelas regras da rubro-negra. */
static bool vermelho(const Ramo *no) {
    return no && no->vermelho;
}

/* Pedir preto para uma raiz que já é preta custa zero mudanças. */
static void pintar(Ramo *no, bool cor, ArvoreMetricas *m) {
    if (no->vermelho != cor) {
        no->vermelho = cor;
        m->alteracoes_cor++;
    }
}

/* Quem sobe herda a cor do antigo pai. Quem desce passa a vermelho.
 * Cada correção considera a nova raiz do ramo, já depois do giro. */
static Ramo *ajustar_rb(Ramo *no, ArvoreMetricas *m) {
    if (vermelho(no->dir) && !vermelho(no->esq)) {
        no = girar_esquerda(no, m);
        pintar(no, no->esq->vermelho, m);
        pintar(no->esq, true, m);
    }
    if (vermelho(no->esq) && vermelho(no->esq->esq)) {
        no = girar_direita(no, m);
        pintar(no, no->dir->vermelho, m);
        pintar(no->dir, true, m);
    }
    /* Dois filhos vermelhos passam a pretos. A mudança no pai
     * será examinada no próximo nível da volta da inserção. */
    if (vermelho(no->esq) && vermelho(no->dir)) {
        pintar(no, !no->vermelho, m);
        pintar(no->esq, false, m);
        pintar(no->dir, false, m);
    }
    return no;
}

/* O nó nasce vermelho. Tornar a primeira raiz preta conta como
 * uma mudança efetiva, assim como nas inserções seguintes. */
bool arvore_rb_adicionar(RBT *rb, const char *chave, uint64_t offset) {
    if (!balanceada_inserir(&rb->base, chave, offset, ajustar_rb)) return false;
    pintar(rb->base.raiz, false, &rb->base.medidas);
    return true;
}
