#include "estrutura.h"

#include <stdlib.h>

#include "abb.h"
#include "avl.h"
#include "rubro_negra.h"

struct estrutura_ {
    TipoArvore tipo;
    TipoChave tipo_chave;
    void *arvore;
};

// Cria a TAD específica escolhida na configuração.
Estrutura *estrutura_criar(TipoArvore tipo, TipoChave tipo_chave) {
    Estrutura *nova = calloc(1, sizeof(*nova));
    if (nova == NULL) return NULL;
    nova->tipo = tipo;
    nova->tipo_chave = tipo_chave;

    switch (tipo) {
        case ARVORE_ABB: nova->arvore = abb_criar(tipo_chave); break;
        case ARVORE_AVL: nova->arvore = avl_criar(tipo_chave); break;
        case ARVORE_RUBRO_NEGRA:
            nova->arvore = rubro_negra_criar(tipo_chave);
            break;
        default: free(nova); return NULL;
    }
    if (nova->arvore == NULL) { free(nova); return NULL; }
    return nova;
}

// Insere uma associação chave -> offset na árvore selecionada.
bool estrutura_inserir(Estrutura *estrutura, const char *chave, long long offset) {
    if (estrutura == NULL || estrutura->arvore == NULL || chave == NULL) return false;
    switch (estrutura->tipo) {
        case ARVORE_ABB:
            return abb_inserir((ABB *)estrutura->arvore, chave, offset);
        case ARVORE_AVL:
            return avl_inserir((AVL *)estrutura->arvore, chave, offset);
        case ARVORE_RUBRO_NEGRA:
            return rubro_negra_inserir((RubroNegra *)estrutura->arvore, chave, offset);
        default: return false;
    }
}

// Busca uma chave e devolve o item associado, sem transferir sua posse.
const ITEM *estrutura_buscar(const Estrutura *estrutura, const char *chave) {
    if (estrutura == NULL || estrutura->arvore == NULL || chave == NULL) return NULL;
    switch (estrutura->tipo) {
        case ARVORE_ABB: return abb_buscar((ABB *)estrutura->arvore, chave);
        case ARVORE_AVL: return avl_buscar((AVL *)estrutura->arvore, chave);
        case ARVORE_RUBRO_NEGRA:
            return rubro_negra_buscar((RubroNegra *)estrutura->arvore, chave);
        default: return NULL;
    }
}

// Acessores das métricas e dos tipos da árvore selecionada.
size_t estrutura_num_chaves(const Estrutura *estrutura) {
    if (estrutura == NULL || estrutura->arvore == NULL) return 0;
    switch (estrutura->tipo) {
        case ARVORE_ABB: return abb_num_chaves((ABB *)estrutura->arvore);
        case ARVORE_AVL: return avl_num_chaves((AVL *)estrutura->arvore);
        case ARVORE_RUBRO_NEGRA:
            return rubro_negra_num_chaves((RubroNegra *)estrutura->arvore);
        default: return 0;
    }
}
// Retorna a altura da árvore selecionada.
int estrutura_altura(const Estrutura *estrutura) {
    if (estrutura == NULL || estrutura->arvore == NULL) return 0;
    switch (estrutura->tipo) {
        case ARVORE_ABB: return abb_altura((ABB *)estrutura->arvore);
        case ARVORE_AVL: return avl_altura((AVL *)estrutura->arvore);
        case ARVORE_RUBRO_NEGRA:
            return rubro_negra_altura((RubroNegra *)estrutura->arvore);
        default: return 0;
    }
}
// Retorna o número de comparações realizadas pela árvore.
size_t estrutura_comparacoes(const Estrutura *estrutura) {
    if (estrutura == NULL || estrutura->arvore == NULL) return 0;
    switch (estrutura->tipo) {
        case ARVORE_ABB: return abb_comparacoes((ABB *)estrutura->arvore);
        case ARVORE_AVL: return avl_comparacoes((AVL *)estrutura->arvore);
        case ARVORE_RUBRO_NEGRA:
            return rubro_negra_comparacoes((RubroNegra *)estrutura->arvore);
        default: return 0;
    }
}
// Retorna a quantidade de rotações elementares realizadas.
size_t estrutura_rotacoes(const Estrutura *estrutura) {
    if (estrutura == NULL || estrutura->arvore == NULL) return 0;
    switch (estrutura->tipo) {
        case ARVORE_ABB: return abb_rotacoes((ABB *)estrutura->arvore);
        case ARVORE_AVL: return avl_rotacoes((AVL *)estrutura->arvore);
        case ARVORE_RUBRO_NEGRA:
            return rubro_negra_rotacoes((RubroNegra *)estrutura->arvore);
        default: return 0;
    }
}
// Retorna a quantidade de alterações efetivas de cor.
size_t estrutura_recores(const Estrutura *estrutura) {
    if (estrutura == NULL || estrutura->arvore == NULL) return 0;
    switch (estrutura->tipo) {
        case ARVORE_ABB: return abb_recores((ABB *)estrutura->arvore);
        case ARVORE_AVL: return avl_recores((AVL *)estrutura->arvore);
        case ARVORE_RUBRO_NEGRA:
            return rubro_negra_recores((RubroNegra *)estrutura->arvore);
        default: return 0;
    }
}
// Retorna o tipo de árvore armazenado na estrutura.
TipoArvore estrutura_tipo(const Estrutura *estrutura) {
    return estrutura == NULL ? ARVORE_ABB : estrutura->tipo;
}
// Retorna o tipo da chave usada nas comparações.
TipoChave estrutura_tipo_chave(const Estrutura *estrutura) {
    return estrutura == NULL ? CHAVE_TEXTO : estrutura->tipo_chave;
}

// Persiste a topologia por meio do TAD específico.
bool estrutura_salvar(const Estrutura *estrutura, FILE *arquivo) {
    if (estrutura == NULL || estrutura->arvore == NULL || arquivo == NULL) return false;
    switch (estrutura->tipo) {
        case ARVORE_ABB: return abb_salvar((ABB *)estrutura->arvore, arquivo);
        case ARVORE_AVL: return avl_salvar((AVL *)estrutura->arvore, arquivo);
        case ARVORE_RUBRO_NEGRA:
            return rubro_negra_salvar((RubroNegra *)estrutura->arvore, arquivo);
        default: return false;
    }
}

// Restaura a topologia usando o módulo da árvore salvo no cabeçalho.
Estrutura *estrutura_carregar(FILE *arquivo, TipoArvore tipo, TipoChave tipo_chave) {
    if (arquivo == NULL) return NULL;
    Estrutura *nova = calloc(1, sizeof(*nova));
    if (nova == NULL) return NULL;
    nova->tipo = tipo;
    nova->tipo_chave = tipo_chave;

    switch (tipo) {
        case ARVORE_ABB: nova->arvore = abb_carregar(arquivo, tipo_chave); break;
        case ARVORE_AVL: nova->arvore = avl_carregar(arquivo, tipo_chave); break;
        case ARVORE_RUBRO_NEGRA:
            nova->arvore = rubro_negra_carregar(arquivo, tipo_chave);
            break;
        default: break;
    }
    if (nova->arvore == NULL) { free(nova); return NULL; }
    return nova;
}

// Libera a estrutura e todos os recursos que ela administra.
void estrutura_apagar(Estrutura **estrutura) {
    if (estrutura == NULL || *estrutura == NULL) return;
    switch ((*estrutura)->tipo) {
        case ARVORE_ABB: abb_apagar((ABB **)&(*estrutura)->arvore); break;
        case ARVORE_AVL: avl_apagar((AVL **)&(*estrutura)->arvore); break;
        case ARVORE_RUBRO_NEGRA:
            rubro_negra_apagar((RubroNegra **)&(*estrutura)->arvore);
            break;
        default: break;
    }
    free(*estrutura);
    *estrutura = NULL;
}
