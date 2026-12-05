
#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include "avl.h"
#include "item.h"

typedef struct no_ NO;

struct no_ {
    NO *pai, *esq, *dir;
    ITEM *item;
    int fator;
    int altura;
};

struct avl_ {
    NO *raiz;
    int tam;
};

static int avl_altura_no(NO *no) {
    if (no == NULL) {
        return -1;
    }

    return no->altura;
}

static void avl_atualizar_no(NO *no) {
    if (no == NULL) {
        return;
    }

    int he = avl_altura_no(no->esq);
    int hd = avl_altura_no(no->dir);

    no->fator = he - hd;

    if (he > hd) {
        no->altura = he + 1;
    }
    else {
        no->altura = hd + 1;
    }
}

static NO *no_criar(ITEM *item) {
    NO *novo = malloc(sizeof(NO));

    if (novo == NULL) {
        return NULL;
    }

    novo->pai = NULL;
    novo->esq = NULL;
    novo->dir = NULL;
    novo->item = item;
    novo->fator = 0;
    novo->altura = 0;

    return novo;
}

static void no_apagar(NO **no) {
    if (no == NULL || *no == NULL) {
        return;
    }

    free(*no);
    *no = NULL;
}

AVL *avl_criar(void) {
    AVL *nova = malloc(sizeof(AVL));

    if (nova == NULL) {
        return NULL;
    }

    nova->raiz = NULL;
    nova->tam = 0;

    return nova;
}

static void avl_rotacao(AVL *avl, NO *z) {
    if (avl == NULL || z == NULL) {
        return;
    }

    NO *y;
    NO *x;
    NO *pai = z->pai;

    if (z->fator > 1) {
        y = z->esq;

        if (y == NULL) {
            return;
        }

        if (y->fator >= 0) {
            if (pai == NULL) {
                avl->raiz = y;
            }
            else if (pai->esq == z) {
                pai->esq = y;
            }
            else {
                pai->dir = y;
            }

            y->pai = pai;

            z->esq = y->dir;

            if (z->esq != NULL) {
                z->esq->pai = z;
            }

            y->dir = z;
            z->pai = y;

            avl_atualizar_no(z);
            avl_atualizar_no(y);
        }
        else {
            x = y->dir;

            if (x == NULL) {
                return;
            }

            if (pai == NULL) {
                avl->raiz = x;
            }
            else if (pai->esq == z) {
                pai->esq = x;
            }
            else {
                pai->dir = x;
            }

            x->pai = pai;

            y->dir = x->esq;

            if (y->dir != NULL) {
                y->dir->pai = y;
            }

            z->esq = x->dir;

            if (z->esq != NULL) {
                z->esq->pai = z;
            }

            x->esq = y;
            y->pai = x;

            x->dir = z;
            z->pai = x;

            avl_atualizar_no(y);
            avl_atualizar_no(z);
            avl_atualizar_no(x);
        }
    }
    else {
        y = z->dir;

        if (y == NULL) {
            return;
        }

        if (y->fator <= 0) {
            if (pai == NULL) {
                avl->raiz = y;
            }
            else if (pai->esq == z) {
                pai->esq = y;
            }
            else {
                pai->dir = y;
            }

            y->pai = pai;

            z->dir = y->esq;

            if (z->dir != NULL) {
                z->dir->pai = z;
            }

            y->esq = z;
            z->pai = y;

            avl_atualizar_no(z);
            avl_atualizar_no(y);
        }
        else {
            x = y->esq;

            if (x == NULL) {
                return;
            }

            if (pai == NULL) {
                avl->raiz = x;
            }
            else if (pai->esq == z) {
                pai->esq = x;
            }
            else {
                pai->dir = x;
            }

            x->pai = pai;

            z->dir = x->esq;

            if (z->dir != NULL) {
                z->dir->pai = z;
            }

            y->esq = x->dir;

            if (y->esq != NULL) {
                y->esq->pai = y;
            }

            x->esq = z;
            z->pai = x;

            x->dir = y;
            y->pai = x;

            avl_atualizar_no(z);
            avl_atualizar_no(y);
            avl_atualizar_no(x);
        }
    }
}

static void avl_atualizar_fatores(AVL *avl, NO *no) {
    while (no != NULL) {
        NO *pai = no->pai;

        if (pai == NULL) {
            return;
        }

        avl_atualizar_no(pai);

        if (pai->fator == 0) {
            return;
        }

        if (pai->fator == 2 || pai->fator == -2) {
            avl_rotacao(avl, pai);
            return;
        }

        no = pai;
    }
}

bool avl_adicionar(AVL *avl, ITEM *item) {
    if (avl == NULL || item == NULL) {
        return false;
    }

    NO *no = no_criar(item);

    if (no == NULL) {
        return false;
    }

    NO *atual = avl->raiz;

    if (atual == NULL) {
        avl->raiz = no;
        avl->tam++;
        return true;
    }

    while (1) {
        if (item_get_element(item) < item_get_element(atual->item)) {
            if (atual->esq == NULL) {
                atual->esq = no;
                no->pai = atual;
                break;
            }

            atual = atual->esq;
        }
        else if (item_get_element(item) > item_get_element(atual->item)) {
            if (atual->dir == NULL) {
                atual->dir = no;
                no->pai = atual;
                break;
            }

            atual = atual->dir;
        }
        else {
            no_apagar(&no);
            return false;
        }
    }

    avl->tam++;

    avl_atualizar_fatores(avl, no);

    return true;
}

static void avl_pre_order_private(NO *no, bool *primeiro) {
    if (no == NULL) {
        return;
    }

    if (!(*primeiro)) {
        printf(" ");
    }

    printf("%d", item_get_element(no->item));
    *primeiro = false;

    avl_pre_order_private(no->esq, primeiro);
    avl_pre_order_private(no->dir, primeiro);
}

void avl_pre_order(AVL *avl) {
    if (avl == NULL) {
        return;
    }

    bool primeiro = true;

    printf("Log Pre-ordem: ");
    avl_pre_order_private(avl->raiz, &primeiro);
    printf("\n");
}

void avl_buscar_altura(AVL *avl, int x) {
    if (avl == NULL) {
        return;
    }

    NO *atual = avl->raiz;

    while (atual != NULL) {
        int elemento = item_get_element(atual->item);

        if (elemento == x) {
            printf("Commit %d encontrado com altura %d!\n",
                   x, atual->altura);
            return;
        }

        if (x < elemento) {
            atual = atual->esq;
        }
        else {
            atual = atual->dir;
        }
    }

    printf("Erro: Commit %d nao encontrado!\n", x);
}

static void avl_apagar_privado(NO **no) {
    if (no == NULL || *no == NULL) {
        return;
    }

    avl_apagar_privado(&(*no)->esq);
    avl_apagar_privado(&(*no)->dir);

    item_apagar(&(*no)->item);
    no_apagar(no);
}

void avl_apagar(AVL **avl) {
    if (avl == NULL || *avl == NULL) {
        return;
    }

    avl_apagar_privado(&(*avl)->raiz);

    free(*avl);
    *avl = NULL;
}
