#ifndef ABB_H
#define ABB_H

#include "arvore.h"

typedef struct abb_ ABB;
typedef bool (*ABBVisitar)(const ITEM *item, void *contexto);

/* A ABB mantém o comparador escolhido para a coluna durante toda a vida. */
ABB *abb_criar(ArvoreComparar comparar);
bool abb_adicionar(ABB *abb, const char *chave, uint64_t offset);
const ITEM *abb_buscar(ABB *abb, const char *chave);
bool abb_metricas(const ABB *abb, ArvoreMetricas *destino);
uint64_t abb_tamanho(const ABB *abb);

/* A visita recebe cada item uma vez e pode retornar false para parar. */
bool abb_em_ordem(const ABB *abb, ABBVisitar visitar, void *contexto);
void abb_apagar(ABB **abb);

#include "formato.h"
bool abb_salvar(const ABB *abb, Fluxo *f);
bool abb_restaurar(ABB *abb, Fluxo *f, uint64_t tamanho_csv);
#endif
