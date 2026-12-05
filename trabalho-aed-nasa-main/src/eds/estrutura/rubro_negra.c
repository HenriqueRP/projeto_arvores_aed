#include "rubro_negra.h"

#include <stdint.h>
#include <stdlib.h>
#include <string.h>

struct no_rubro_negra {
    ITEM *item;
    struct no_rubro_negra *esq;
    struct no_rubro_negra *dir;
    int altura;
    bool vermelho;
};

struct rubro_negra_ {
    struct no_rubro_negra *raiz;
    TipoChave tipo_chave;
    size_t n_chaves;
    size_t comparacoes;
    size_t rotacoes;
    size_t recores;
};

// Devolve a altura de uma subárvore, usando zero para árvore vazia.
static int altura_no(const struct no_rubro_negra *no) {
    return no == NULL ? 0 : no->altura;
}

// Atualiza a altura depois de uma inserção ou rotação.
static void atualizar_altura(struct no_rubro_negra *no) {
    if (no == NULL) return;
    int esq = altura_no(no->esq);
    int dir = altura_no(no->dir);
    no->altura = 1 + (esq > dir ? esq : dir);
}

// Altera a cor e conta somente mudanças efetivas.
static void definir_cor(RubroNegra *arvore, struct no_rubro_negra *no,
                        bool vermelha) {
    if (no != NULL && no->vermelho != vermelha) {
        no->vermelho = vermelha;
        arvore->recores++;
    }
}

// Informa se um nó existe e está vermelho.
static bool eh_vermelho(const struct no_rubro_negra *no) {
    return no != NULL && no->vermelho;
}

// Cria um nó rubro-negro novo com ligação vermelha.
static struct no_rubro_negra *no_criar(const char *chave, TipoChave tipo,
                                       long long offset) {
    struct no_rubro_negra *novo = calloc(1, sizeof(*novo));
    if (novo == NULL) return NULL;
    novo->item = item_criar(chave, tipo, offset);
    if (novo->item == NULL) { free(novo); return NULL; }
    novo->altura = 1;
    novo->vermelho = true;
    return novo;
}

// Rotaciona à esquerda, transfere a cor antiga e contabiliza a operação.
static struct no_rubro_negra *rotacionar_esquerda(
        RubroNegra *arvore, struct no_rubro_negra *raiz) {
    struct no_rubro_negra *novo = raiz->dir;
    raiz->dir = novo->esq;
    novo->esq = raiz;
    definir_cor(arvore, novo, raiz->vermelho);
    definir_cor(arvore, raiz, true);
    atualizar_altura(raiz);
    atualizar_altura(novo);
    arvore->rotacoes++;
    return novo;
}

// Rotaciona à direita, transfere a cor antiga e contabiliza a operação.
static struct no_rubro_negra *rotacionar_direita(
        RubroNegra *arvore, struct no_rubro_negra *raiz) {
    struct no_rubro_negra *novo = raiz->esq;
    raiz->esq = novo->dir;
    novo->dir = raiz;
    definir_cor(arvore, novo, raiz->vermelho);
    definir_cor(arvore, raiz, true);
    atualizar_altura(raiz);
    atualizar_altura(novo);
    arvore->rotacoes++;
    return novo;
}

// Inverte as cores do nó e dos filhos presentes.
static void inverter_cores(RubroNegra *arvore, struct no_rubro_negra *no) {
    if (no == NULL) return;
    definir_cor(arvore, no, !no->vermelho);
    if (no->esq != NULL) definir_cor(arvore, no->esq, !no->esq->vermelho);
    if (no->dir != NULL) definir_cor(arvore, no->dir, !no->dir->vermelho);
}

// Corrige ligações e cores locais segundo a variante esquerda-inclinada.
static struct no_rubro_negra *corrigir(RubroNegra *arvore,
                                       struct no_rubro_negra *no) {
    if (eh_vermelho(no->dir) && !eh_vermelho(no->esq))
        no = rotacionar_esquerda(arvore, no);
    if (eh_vermelho(no->esq) && eh_vermelho(no->esq->esq))
        no = rotacionar_direita(arvore, no);
    if (eh_vermelho(no->esq) && eh_vermelho(no->dir))
        inverter_cores(arvore, no);
    atualizar_altura(no);
    return no;
}

// Insere recursivamente e restaura as propriedades da árvore rubro-negra.
static struct no_rubro_negra *inserir_no(
        RubroNegra *arvore, struct no_rubro_negra *raiz,
        const char *chave, long long offset, bool *sucesso, bool *nova_chave) {
    if (raiz == NULL) {
        struct no_rubro_negra *novo = no_criar(chave, arvore->tipo_chave, offset);
        if (novo == NULL) { *sucesso = false; return NULL; }
        *nova_chave = true;
        return novo;
    }

    arvore->comparacoes++;
    int comparacao = item_comparar(raiz->item, chave);
    if (comparacao == 0) {
        *sucesso = item_adicionar_offset(raiz->item, offset);
        return raiz;
    }
    if (comparacao > 0)
        raiz->esq = inserir_no(arvore, raiz->esq, chave, offset, sucesso, nova_chave);
    else
        raiz->dir = inserir_no(arvore, raiz->dir, chave, offset, sucesso, nova_chave);

    if (!*sucesso) return raiz;
    return corrigir(arvore, raiz);
}

// Cria uma rubro-negra vazia com o comparador da coluna escolhida.
RubroNegra *rubro_negra_criar(TipoChave tipo_chave) {
    if (tipo_chave < CHAVE_TEXTO || tipo_chave > CHAVE_BOOLEANO) return NULL;
    RubroNegra *nova = calloc(1, sizeof(*nova));
    if (nova != NULL) nova->tipo_chave = tipo_chave;
    return nova;
}

// Insere uma chave e seu offset, agrupando chaves repetidas no mesmo nó.
bool rubro_negra_inserir(RubroNegra *arvore, const char *chave, long long offset) {
    if (arvore == NULL || chave == NULL || offset < 0) return false;
    bool sucesso = true;
    bool nova_chave = false;
    arvore->raiz = inserir_no(arvore, arvore->raiz, chave, offset,
                              &sucesso, &nova_chave);
    if (arvore->raiz != NULL) definir_cor(arvore, arvore->raiz, false);
    if (sucesso && nova_chave) arvore->n_chaves++;
    return sucesso;
}

// Busca uma chave percorrendo a rubro-negra balanceada.
const ITEM *rubro_negra_buscar(const RubroNegra *arvore, const char *chave) {
    if (arvore == NULL || chave == NULL) return NULL;
    RubroNegra *mutavel = (RubroNegra *)arvore;
    struct no_rubro_negra *atual = arvore->raiz;
    while (atual != NULL) {
        mutavel->comparacoes++;
        int comparacao = item_comparar(atual->item, chave);
        if (comparacao == 0) return atual->item;
        atual = comparacao > 0 ? atual->esq : atual->dir;
    }
    return NULL;
}

// Acessores de quantidade de chaves, altura e operações realizadas.
size_t rubro_negra_num_chaves(const RubroNegra *a) { return a == NULL ? 0 : a->n_chaves; }
int rubro_negra_altura(const RubroNegra *a) { return a == NULL ? 0 : altura_no(a->raiz); }
size_t rubro_negra_comparacoes(const RubroNegra *a) { return a == NULL ? 0 : a->comparacoes; }
size_t rubro_negra_rotacoes(const RubroNegra *a) { return a == NULL ? 0 : a->rotacoes; }
size_t rubro_negra_recores(const RubroNegra *a) { return a == NULL ? 0 : a->recores; }

// Grava um nó com sua cor, altura, chave, offsets e subárvores.
static bool salvar_no(FILE *arquivo, const struct no_rubro_negra *no) {
    uint8_t presente = no == NULL ? 0u : 1u;
    if (fwrite(&presente, sizeof(presente), 1, arquivo) != 1) return false;
    if (no == NULL) return true;

    uint64_t tamanho = (uint64_t)strlen(item_get_chave(no->item));
    uint64_t quantidade = (uint64_t)item_num_offsets(no->item);
    int32_t altura = (int32_t)no->altura;
    uint8_t cor = no->vermelho ? 1u : 0u;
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

// Persiste a topologia, as cores e as alturas da rubro-negra.
bool rubro_negra_salvar(const RubroNegra *arvore, FILE *arquivo) {
    return arvore != NULL && arquivo != NULL && salvar_no(arquivo, arvore->raiz);
}

// Reconstrói recursivamente um nó rubro-negro e preserva sua cor original.
static struct no_rubro_negra *carregar_no(FILE *arquivo, TipoChave tipo,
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
        quantidade > 100000000 || altura <= 0 || cor > 1) {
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
    struct no_rubro_negra *no = calloc(1, sizeof(*no));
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
    no->vermelho = cor != 0;
    (*n_chaves)++;
    no->esq = carregar_no(arquivo, tipo, sucesso, n_chaves);
    if (!*sucesso) return no;
    no->dir = carregar_no(arquivo, tipo, sucesso, n_chaves);
    return no;
}

// Carrega a topologia persistida e restaura as propriedades de cor.
RubroNegra *rubro_negra_carregar(FILE *arquivo, TipoChave tipo_chave) {
    if (arquivo == NULL) return NULL;
    RubroNegra *arvore = rubro_negra_criar(tipo_chave);
    if (arvore == NULL) return NULL;
    bool sucesso = true;
    arvore->raiz = carregar_no(arquivo, tipo_chave, &sucesso, &arvore->n_chaves);
    if (!sucesso || (arvore->raiz != NULL && arvore->raiz->vermelho)) {
        rubro_negra_apagar(&arvore);
        return NULL;
    }
    arvore->comparacoes = 0;
    arvore->rotacoes = 0;
    arvore->recores = 0;
    return arvore;
}

// Libera recursivamente todos os nós e itens da rubro-negra.
static void apagar_no(struct no_rubro_negra *no) {
    if (no == NULL) return;
    apagar_no(no->esq);
    apagar_no(no->dir);
    item_apagar(&no->item);
    free(no);
}

// Libera todos os nós e itens da rubro-negra.
void rubro_negra_apagar(RubroNegra **arvore) {
    if (arvore == NULL || *arvore == NULL) return;
    apagar_no((*arvore)->raiz);
    free(*arvore);
    *arvore = NULL;
}
