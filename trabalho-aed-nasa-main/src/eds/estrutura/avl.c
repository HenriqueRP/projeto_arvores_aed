#include "avl.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct no_avl {
    ITEM *item;
    struct no_avl *esq;
    struct no_avl *dir;
    int altura;
};

struct avl_ {
    struct no_avl *raiz;
    TipoChave tipo_chave;
    size_t n_chaves;
    size_t comparacoes;
    size_t rotacoes;
};

// Devolve a altura de uma subárvore, usando zero para árvore vazia.
static int altura_no(const struct no_avl *no) {
    return no == NULL ? 0 : no->altura;
}

// Retorna o maior valor entre duas alturas.
static int maior(int a, int b) { return a > b ? a : b; }

// Atualiza a altura de um nó depois de uma alteração em seus filhos.
static void atualizar_altura(struct no_avl *no) {
    if (no != NULL) no->altura = 1 + maior(altura_no(no->esq), altura_no(no->dir));
}

// Calcula o fator de balanceamento da subárvore enraizada no nó.
static int fator_balanceamento(const struct no_avl *no) {
    return no == NULL ? 0 : altura_no(no->esq) - altura_no(no->dir);
}

// Cria um nó AVL e associa a ele a primeira posição do registro.
static struct no_avl *no_criar(const char *chave, TipoChave tipo, long long offset) {
    struct no_avl *novo = calloc(1, sizeof(*novo));
    if (novo == NULL) return NULL;
    novo->item = item_criar(chave, tipo, offset);
    if (novo->item == NULL) { free(novo); return NULL; }
    novo->altura = 1;
    return novo;
}

// Rotaciona para a esquerda e atualiza as alturas dos dois nós envolvidos.
static struct no_avl *rotacionar_esquerda(AVL *avl, struct no_avl *raiz) {
    struct no_avl *novo = raiz->dir;
    raiz->dir = novo->esq;
    novo->esq = raiz;
    atualizar_altura(raiz);
    atualizar_altura(novo);
    avl->rotacoes++;
    return novo;
}

// Rotaciona para a direita e atualiza as alturas dos dois nós envolvidos.
static struct no_avl *rotacionar_direita(AVL *avl, struct no_avl *raiz) {
    struct no_avl *novo = raiz->esq;
    raiz->esq = novo->dir;
    novo->dir = raiz;
    atualizar_altura(raiz);
    atualizar_altura(novo);
    avl->rotacoes++;
    return novo;
}

// Restaura o fator de balanceamento AVL e contabiliza rotações elementares.
static struct no_avl *balancear(AVL *avl, struct no_avl *raiz) {
    if (raiz == NULL) return NULL;
    atualizar_altura(raiz);
    int fator = fator_balanceamento(raiz);

    if (fator > 1) {
        if (fator_balanceamento(raiz->esq) < 0)
            raiz->esq = rotacionar_esquerda(avl, raiz->esq);
        return rotacionar_direita(avl, raiz);
    }
    if (fator < -1) {
        if (fator_balanceamento(raiz->dir) > 0)
            raiz->dir = rotacionar_direita(avl, raiz->dir);
        return rotacionar_esquerda(avl, raiz);
    }
    return raiz;
}

// Insere recursivamente e rebalanceia cada ancestral do caminho de inserção.
static struct no_avl *inserir_no(AVL *avl, struct no_avl *raiz,
                                 const char *chave, long long offset,
                                 bool *sucesso, bool *nova_chave) {
    if (raiz == NULL) {
        struct no_avl *novo = no_criar(chave, avl->tipo_chave, offset);
        if (novo == NULL) { *sucesso = false; return NULL; }
        *nova_chave = true;
        return novo;
    }

    avl->comparacoes++;
    int comparacao = item_comparar(raiz->item, chave);
    if (comparacao == 0) {
        *sucesso = item_adicionar_offset(raiz->item, offset);
        return raiz;
    }
    if (comparacao > 0)
        raiz->esq = inserir_no(avl, raiz->esq, chave, offset, sucesso, nova_chave);
    else
        raiz->dir = inserir_no(avl, raiz->dir, chave, offset, sucesso, nova_chave);

    if (!*sucesso) return raiz;
    return balancear(avl, raiz);
}

// Cria uma AVL vazia com o comparador da coluna escolhida.
AVL *avl_criar(TipoChave tipo_chave) {
    if (tipo_chave < CHAVE_TEXTO || tipo_chave > CHAVE_BOOLEANO) return NULL;
    AVL *nova = calloc(1, sizeof(*nova));
    if (nova != NULL) nova->tipo_chave = tipo_chave;
    return nova;
}

// Insere uma chave e seu offset, agrupando chaves repetidas no mesmo nó.
bool avl_inserir(AVL *avl, const char *chave, long long offset) {
    if (avl == NULL || chave == NULL || offset < 0) return false;
    bool sucesso = true;
    bool nova_chave = false;
    avl->raiz = inserir_no(avl, avl->raiz, chave, offset, &sucesso, &nova_chave);
    if (sucesso && nova_chave) avl->n_chaves++;
    return sucesso;
}

// Busca uma chave percorrendo a AVL balanceada.
const ITEM *avl_buscar(const AVL *avl, const char *chave) {
    if (avl == NULL || chave == NULL) return NULL;
    AVL *mutavel = (AVL *)avl;
    struct no_avl *atual = avl->raiz;
    while (atual != NULL) {
        mutavel->comparacoes++;
        int comparacao = item_comparar(atual->item, chave);
        if (comparacao == 0) return atual->item;
        atual = comparacao > 0 ? atual->esq : atual->dir;
    }
    return NULL;
}

// Acessores de quantidade de chaves, altura e operações realizadas.
size_t avl_num_chaves(const AVL *avl) { return avl == NULL ? 0 : avl->n_chaves; }
int avl_altura(const AVL *avl) { return avl == NULL ? 0 : altura_no(avl->raiz); }
size_t avl_comparacoes(const AVL *avl) { return avl == NULL ? 0 : avl->comparacoes; }
size_t avl_rotacoes(const AVL *avl) { return avl == NULL ? 0 : avl->rotacoes; }
size_t avl_recores(const AVL *avl) { (void)avl; return 0; }

// Grava um nó AVL em pré-ordem e marca explicitamente subárvores vazias.
static bool salvar_no(FILE *arquivo, const struct no_avl *no) {
    uint8_t presente = no == NULL ? 0u : 1u;
    if (fwrite(&presente, sizeof(presente), 1, arquivo) != 1) return false;
    if (no == NULL) return true;

    uint64_t tamanho = (uint64_t)strlen(item_get_chave(no->item));
    uint64_t quantidade = (uint64_t)item_num_offsets(no->item);
    int32_t altura = (int32_t)no->altura;
    uint8_t cor = 0;
    if (fwrite(&tamanho, sizeof(tamanho), 1, arquivo) != 1 ||
        fwrite(&quantidade, sizeof(quantidade), 1, arquivo) != 1 ||
        fwrite(&altura, sizeof(altura), 1, arquivo) != 1 ||
        fwrite(&cor, sizeof(cor), 1, arquivo) != 1) return false;

    const char *chave = item_get_chave(no->item);
    if (tamanho > 0 && fwrite(chave, 1, (size_t)tamanho, arquivo) != tamanho)
        return false;
    for (size_t i = 0; i < (size_t)quantidade; i++) {
        int64_t offset = (int64_t)item_get_offset(no->item, i);
        if (fwrite(&offset, sizeof(offset), 1, arquivo) != 1) return false;
    }
    return salvar_no(arquivo, no->esq) && salvar_no(arquivo, no->dir);
}

// Persiste a topologia da AVL e as alturas necessárias ao balanceamento.
bool avl_salvar(const AVL *avl, FILE *arquivo) {
    return avl != NULL && arquivo != NULL && salvar_no(arquivo, avl->raiz);
}

// Reconstrói recursivamente um nó AVL sem reutilizar ponteiros persistidos.
static struct no_avl *carregar_no(FILE *arquivo, TipoChave tipo,
                                  bool *sucesso, size_t *n_chaves) {
    uint8_t presente;
    if (fread(&presente, sizeof(presente), 1, arquivo) != 1 || presente > 1) {
        *sucesso = false; return NULL;
    }
    if (presente == 0) return NULL;

    uint64_t tamanho, quantidade;
    int32_t altura;
    uint8_t cor;
    if (fread(&tamanho, sizeof(tamanho), 1, arquivo) != 1 ||
        fread(&quantidade, sizeof(quantidade), 1, arquivo) != 1 ||
        fread(&altura, sizeof(altura), 1, arquivo) != 1 ||
        fread(&cor, sizeof(cor), 1, arquivo) != 1 ||
        tamanho > 16 * 1024 * 1024 || quantidade == 0 ||
        quantidade > 100000000 || altura <= 0 || cor != 0) {
        *sucesso = false; return NULL;
    }

    char *chave = malloc((size_t)tamanho + 1);
    if (chave == NULL) { *sucesso = false; return NULL; }
    if (tamanho > 0 && fread(chave, 1, (size_t)tamanho, arquivo) != tamanho) {
        free(chave); *sucesso = false; return NULL;
    }
    chave[tamanho] = '\0';

    int64_t primeiro_offset;
    if (fread(&primeiro_offset, sizeof(primeiro_offset), 1, arquivo) != 1 ||
        primeiro_offset < 0) {
        free(chave); *sucesso = false; return NULL;
    }
    struct no_avl *no = calloc(1, sizeof(*no));
    if (no == NULL) { free(chave); *sucesso = false; return NULL; }
    no->item = item_criar(chave, tipo, (long long)primeiro_offset);
    free(chave);
    if (no->item == NULL) { free(no); *sucesso = false; return NULL; }

    for (uint64_t i = 1; i < quantidade; i++) {
        int64_t offset;
        if (fread(&offset, sizeof(offset), 1, arquivo) != 1 || offset < 0 ||
            !item_adicionar_offset(no->item, (long long)offset)) {
            *sucesso = false; return no;
        }
    }
    no->altura = (int)altura;
    (*n_chaves)++;
    no->esq = carregar_no(arquivo, tipo, sucesso, n_chaves);
    if (!*sucesso) return no;
    no->dir = carregar_no(arquivo, tipo, sucesso, n_chaves);
    return no;
}

// Carrega a topologia persistida de uma AVL.
AVL *avl_carregar(FILE *arquivo, TipoChave tipo_chave) {
    if (arquivo == NULL) return NULL;
    AVL *avl = avl_criar(tipo_chave);
    if (avl == NULL) return NULL;
    bool sucesso = true;
    avl->raiz = carregar_no(arquivo, tipo_chave, &sucesso, &avl->n_chaves);
    if (!sucesso) { avl_apagar(&avl); return NULL; }
    avl->comparacoes = 0;
    avl->rotacoes = 0;
    return avl;
}

// Libera recursivamente todos os nós e itens da AVL.
static void apagar_no(struct no_avl *no) {
    if (no == NULL) return;
    apagar_no(no->esq);
    apagar_no(no->dir);
    item_apagar(&no->item);
    free(no);
}

// Libera todos os nós e itens da AVL.
void avl_apagar(AVL **avl) {
    if (avl == NULL || *avl == NULL) return;
    apagar_no((*avl)->raiz);
    free(*avl);
    *avl = NULL;
}
