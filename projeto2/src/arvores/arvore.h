#ifndef ARVORE_H
#define ARVORE_H

#include "item.h"

/* Contrato dos adaptadores das três árvores. Os TADs foram integrados
 * nas etapas 3 e 5. Cada TAD mantém seus próprios nós e regras. */
typedef struct arvore_ ARVORE;
typedef enum { ARVORE_ABB, ARVORE_AVL, ARVORE_RUBRO_NEGRA } ArvoreTipo;

/* O sinal do retorno indica se a primeira chave é menor, igual ou maior.
 * O comparador da coluna deve ser o mesmo na inserção e na busca. */
typedef int (*ArvoreComparar)(const char *a, const char *b);

typedef struct {
    uint64_t registros_indexados;
    uint64_t chaves_distintas;
    uint64_t comparacoes_insercao;
    uint64_t comparacoes_busca;
    uint64_t rotacoes;
    uint64_t alteracoes_cor;
    int64_t altura; /* Árvore vazia = -1. Folha = 0. */
} ArvoreMetricas;

/* Cria uma árvore vazia com o comparador da coluna. Retorna NULL
 * se o tipo for inválido, faltar o comparador ou faltar memória. */
ARVORE *arvore_criar(ArvoreTipo tipo, ArvoreComparar comparar);

/* A árvore cria e assume a posse do item ou acrescenta o offset ao
 * item existente. A chave de entrada continua pertencendo ao leitor.
 * Em caso de falha, retorna false e preserva os registros anteriores. */
bool arvore_inserir(ARVORE *arvore, const char *chave, uint64_t offset);

/* Conta as comparações e empresta o item para leitura até a destruição
 * da árvore. Quem consulta não libera o item. Chave ausente dá NULL. */
const ITEM *arvore_buscar(ARVORE *arvore, const char *chave);

/* Copia os contadores acumulados e a altura atual, sem zerá-los.
 * Retorna false se a árvore ou o destino forem nulos. */
bool arvore_metricas(const ARVORE *arvore, ArvoreMetricas *destino);

/* Libera nós e itens e deixa o ponteiro do chamador nulo. */
void arvore_apagar(ARVORE **arvore);

#include "formato.h"
bool arvore_salvar(const ARVORE *a, Fluxo *f);
bool arvore_restaurar(ARVORE *a, Fluxo *f, uint64_t tamanho);
bool arvore_tipo(const char *nome, ArvoreTipo *tipo);
const char *arvore_nome(const ARVORE *a);
#endif
