#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include "red_black.h"

typedef enum{
    PRE,
    VER
}COR;

typedef struct no NO;
struct no{
    NO *pai, *esq, *dir;
    ITEM *item;
    COR cor;
};

static NO *no_criar(ITEM *item){
    if(item == NULL){
        return NULL;
    }
    NO *novo = (NO*)malloc(sizeof(NO));

    if(novo == NULL){
        return NULL;
    }

    novo->pai = NULL;
    novo->esq = NULL;
    novo->dir = NULL;
    novo->cor = VER;
    novo->item = item;

    return novo;
}

static ITEM *no_apagar(NO **no){
    if(no == NULL || *no == NULL){
        return NULL;
    }

    ITEM *removido = (*no)->item;

    free(*no);
    *no = NULL;

    return removido;
}

struct redblack{
    NO *raiz;
    int tam;
};

RBT *arvore_rb_criar(void){
    RBT *nova = (RBT*)malloc(sizeof(RBT));

    if(nova == NULL){
        return NULL;
    }

    nova->raiz = NULL;
    nova->tam = 0;

    return nova;
}

static void rotacao_esquerda(RBT *tree, NO *no){
    NO *pai = no->pai;
    NO *avo = pai->pai;

    pai->dir = no->esq;
    if(no->esq != NULL)
        no->esq->pai = pai;
    no->esq = pai;
    pai->pai = no;

    if(avo == NULL){
        tree->raiz = no;
    }
    else if(pai == avo->esq){
        avo->esq = no;
    }
    else{
        avo->dir = no;
    }

    no->cor = pai->cor;
    pai->cor = VER;
    no->pai = avo;
}

static void rotacao_direita(RBT *tree, NO *no){
    NO *pai = no->pai;
    NO *avo = pai->pai;

    pai->esq = no->dir;
    if(no->dir != NULL){
        no->dir->pai = pai;
    }
    no->dir = pai;
    pai->pai = no;

    if(avo == NULL){
        tree->raiz = no;
    }
    else if(pai == avo->esq){
        avo->esq = no;
    }
    else{
        avo->dir = no;
    }

    no->pai = avo;

    no->cor = pai->cor;
    pai->cor = VER;
}

static void inversao_cor(NO *no){
    no->cor = !no->cor;
    no->dir->cor = !no->dir->cor;
    no->esq->cor = !no->esq->cor;
}

static bool restruture(RBT *tree, NO *no){
    if(tree == NULL || no == NULL){
        return false;
    }

    NO *atual = no->pai;
    while(atual != NULL){
        if(atual->dir != NULL && atual->dir->cor == VER && (atual->esq == NULL || atual->esq->cor == PRE)){
            rotacao_esquerda(tree, atual->dir);
        }

        if(atual->esq != NULL && atual->esq->esq != NULL && atual->esq->cor == VER && atual->esq->esq->cor == VER){
            rotacao_direita(tree, atual->esq);
        }

        if(atual->dir != NULL && atual->esq != NULL && atual->esq->cor == VER && atual->dir->cor == VER){
            inversao_cor(atual);
        }
        atual = atual->pai;
    }

    tree->raiz->cor = PRE;

    return true;
}

bool arvore_rb_adicionar(RBT *tree, ITEM *item){
    if(tree == NULL || item == NULL){
        return false;
    }
    NO *no = no_criar(item);
    if(no == NULL){
        return false;
    }

    NO *atual = tree->raiz;

    if(atual == NULL){
        tree->raiz = no;
        no->cor = PRE;
        tree->tam++;
        return true;
    }

    while(1){
        if(item_get_element(item) < item_get_element(atual->item)){
            if(atual->esq != NULL){
                atual = atual->esq;
            }
            else{
                atual->esq = no;
                no->pai = atual;
                break;
            }
        }
        else if(item_get_element(item) > item_get_element(atual->item)){
            if(atual->dir != NULL){
                atual = atual->dir;
            }
            else{
                atual->dir = no;
                no->pai = atual;
                break;
            }
        }
        else{
            ITEM *item = no_apagar(&no);
            item_apagar(&item);
            return false;
        }
    }

    if(restruture(tree, no)){
        tree->tam++;
        return true;
    }

    else{
        ITEM *item = no_apagar(&no);
        item_apagar(&item);
        return false;
    }
}

void arvore_rb_buscar(RBT *tree, int x){
    NO *atual =  tree->raiz;

    while(atual != NULL){
        printf("%d", item_get_element(atual->item));
        if(atual->cor == PRE){
            printf("(B) -> ");
        }
        else{
            printf("(R) -> ");
        }
        if(item_get_element(atual->item) == x){
            printf("Encontrado!\n");
            return;
        }

        if(item_get_element(atual->item) < x){
            atual = atual->dir;
        }
        else{
            atual = atual->esq;
        }
    }
    printf("Fugiu!\n");
}

static void arvore_rb_apagar_private(RBT **tree, NO *no){
    if(no == NULL){
        return;
    }
    NO *atual = no;
    if(atual->esq != NULL){
        arvore_rb_apagar_private(tree, atual->esq);
    }
    if(atual->dir != NULL){
        arvore_rb_apagar_private(tree, atual->dir);
    }
    no_apagar(&atual);
}

void arvore_rb_apagar(RBT **tree){
    if(tree == NULL || *tree == NULL){
        return;
    }
    NO *raiz = (*tree)->raiz;
    arvore_rb_apagar_private(tree, raiz);

    free(*tree);
    *tree = NULL;
}