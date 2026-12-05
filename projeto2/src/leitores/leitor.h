#ifndef LEITOR_H
#define LEITOR_H

#include <stdio.h>
#include "arvore.h"

typedef struct leitor_ LEITOR;
typedef enum { LEITOR_ERRO = -1, LEITOR_FIM, LEITOR_OK } LeitorResultado;

/* Abre nasa ou ancine e procura o nome exato da coluna no cabeçalho.
 * Retorna NULL se não conseguir abrir, interpretar ou localizar a coluna. */
LEITOR *leitor_abrir(const char *base, const char *caminho, const char *coluna);

/* A chave pertence ao leitor até a próxima leitura ou fechamento.
 * Passe-a ao ITEM enquanto ela ainda é válida. Campo vazio vira "". */
LeitorResultado leitor_proximo(LEITOR *leitor, const char **chave, uint64_t *offset);

/* Use o mesmo comparador na construção do índice e nas consultas. */
ArvoreComparar leitor_comparador(const LEITOR *leitor);

/* Empresta o cabeçalho original, incluindo a quebra de linha, até fechar. */
const char *leitor_cabecalho(const LEITOR *leitor);

/* Recebe um offset de leitor_proximo e devolve a linha original.
 * O texto vale até a próxima leitura. O cursor fica após essa linha. */
bool leitor_recuperar(LEITOR *leitor, uint64_t offset, const char **linha);

/* Fecha o arquivo, libera os buffers e zera o ponteiro do chamador. */
void leitor_fechar(LEITOR **leitor);

#include <sys/stat.h>
bool leitor_identificar(const LEITOR *leitor, struct stat *dados);
#endif
