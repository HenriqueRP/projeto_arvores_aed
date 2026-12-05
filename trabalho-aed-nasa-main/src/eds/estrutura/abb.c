#include "abb.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct no_abb {
    ITEM *item;
    struct no_abb *esq;
    struct no_abb *dir;
    int altura;
};

struct abb_ {
    struct no_abb *raiz;
    TipoChave tipo_chave;
    size_t n_chaves;
    size_t comparacoes;
};

// Devolve a altura de uma subárvore, usando zero para árvore vazia.
static int altura_no(const struct no_abb *no) {
    return no == NULL ? 0 : no->altura;
}

// Atualiza a altura depois de uma inserção recursiva.
static void atualizar_altura(struct no_abb *no) {
    if (no == NULL) return;
    int esq = altura_no(no->esq);
    int dir = altura_no(no->dir);
    no->altura = 1 + (esq > dir ? esq : dir);
}

// Cria um nó ABB e associa a ele a primeira posição do registro.
static struct no_abb *no_criar(const char *chave, TipoChave tipo, long long offset) {
    struct no_abb *novo = calloc(1, sizeof(*novo));
    if (novo == NULL) return NULL;
    novo->item = item_criar(chave, tipo, offset);
    if (novo->item == NULL) { free(novo); return NULL; }
    novo->altura = 1;
    return novo;
}

// Insere recursivamente sem executar rotações ou balanceamento automático.
static struct no_abb *inserir_no(ABB *abb, struct no_abb *raiz,
                                 const char *chave, long long offset,
                                 bool *sucesso, bool *nova_chave) {
    if (raiz == NULL) {
        struct no_abb *novo = no_criar(chave, abb->tipo_chave, offset);
        if (novo == NULL) { *sucesso = false; return NULL; }
        *nova_chave = true;
        return novo;
    }

    abb->comparacoes++;
    int comparacao = item_comparar(raiz->item, chave);
    if (comparacao == 0) {
        *sucesso = item_adicionar_offset(raiz->item, offset);
        return raiz;
    }
    if (comparacao > 0)
        raiz->esq = inserir_no(abb, raiz->esq, chave, offset, sucesso, nova_chave);
    else
        raiz->dir = inserir_no(abb, raiz->dir, chave, offset, sucesso, nova_chave);

    if (*sucesso) atualizar_altura(raiz);
    return raiz;
}

// Cria uma ABB vazia com o comparador da coluna escolhida.
ABB *abb_criar(TipoChave tipo_chave) {
    if (tipo_chave < CHAVE_TEXTO || tipo_chave > CHAVE_BOOLEANO) return NULL;
    ABB *nova = calloc(1, sizeof(*nova));
    if (nova != NULL) nova->tipo_chave = tipo_chave;
    return nova;
}

// Insere uma chave e seu offset, agrupando chaves repetidas no mesmo nó.
bool abb_inserir(ABB *abb, const char *chave, long long offset) {
    if (abb == NULL || chave == NULL || offset < 0) return false;
    bool sucesso = true;
    bool nova_chave = false;
    abb->raiz = inserir_no(abb, abb->raiz, chave, offset, &sucesso, &nova_chave);
    if (sucesso && nova_chave) abb->n_chaves++;
    return sucesso;
}

// Busca uma chave percorrendo as ligações da ABB.
const ITEM *abb_buscar(const ABB *abb, const char *chave) {
    if (abb == NULL || chave == NULL) return NULL;
    ABB *mutavel = (ABB *)abb;
    struct no_abb *atual = abb->raiz;
    while (atual != NULL) {
        mutavel->comparacoes++;
        int comparacao = item_comparar(atual->item, chave);
        if (comparacao == 0) return atual->item;
        atual = comparacao > 0 ? atual->esq : atual->dir;
    }
    return NULL;
}

// Acessores de quantidade de chaves, altura e operações realizadas.
size_t abb_num_chaves(const ABB *abb) { return abb == NULL ? 0 : abb->n_chaves; }
int abb_altura(const ABB *abb) { return abb == NULL ? 0 : altura_no(abb->raiz); }
size_t abb_comparacoes(const ABB *abb) { return abb == NULL ? 0 : abb->comparacoes; }
size_t abb_rotacoes(const ABB *abb) { (void)abb; return 0; }
size_t abb_recores(const ABB *abb) { (void)abb; return 0; }

// Grava um nó ABB em pré-ordem e marca explicitamente subárvores vazias.
static bool salvar_no(FILE *arquivo, const struct no_abb *no) {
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

// Persiste a topologia da ABB e os offsets de cada chave.
bool abb_salvar(const ABB *abb, FILE *arquivo) {
    return abb != NULL && arquivo != NULL && salvar_no(arquivo, abb->raiz);
}

// Reconstrói recursivamente um nó ABB sem reutilizar ponteiros persistidos.
static struct no_abb *carregar_no(FILE *arquivo, TipoChave tipo,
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
    struct no_abb *no = no_criar(chave, tipo, (long long)primeiro_offset);
    free(chave);
    if (no == NULL) { *sucesso = false; return NULL; }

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

// Carrega a topologia persistida de uma ABB.
ABB *abb_carregar(FILE *arquivo, TipoChave tipo_chave) {
    if (arquivo == NULL) return NULL;
    ABB *abb = abb_criar(tipo_chave);
    if (abb == NULL) return NULL;
    bool sucesso = true;
    abb->raiz = carregar_no(arquivo, tipo_chave, &sucesso, &abb->n_chaves);
    if (!sucesso) { abb_apagar(&abb); return NULL; }
    abb->comparacoes = 0;
    return abb;
}

// Libera recursivamente todos os nós e itens da ABB.
static void apagar_no(struct no_abb *no) {
    if (no == NULL) return;
    apagar_no(no->esq);
    apagar_no(no->dir);
    item_apagar(&no->item);
    free(no);
}

// Libera todos os nós e itens da ABB.
void abb_apagar(ABB **abb) {
    if (abb == NULL || *abb == NULL) return;
    apagar_no((*abb)->raiz);
    free(*abb);
    *abb = NULL;
}
