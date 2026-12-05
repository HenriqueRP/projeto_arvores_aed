#include "report.h"

#include <stdio.h>

// Converte o tipo de árvore para a representação do relatório.
static const char *nome_arvore(TipoArvore tipo) {
    switch (tipo) {
        case ARVORE_ABB: return "abb";
        case ARVORE_AVL: return "avl";
        case ARVORE_RUBRO_NEGRA: return "rubro_negra";
        default: return "desconhecida";
    }
}

// Imprime as métricas exigidas para a construção do índice.
void report_indexacao(bool sucesso, const Config *config,
                      const MetricasIndexacao *leitura,
                      const Estrutura *arvore, double build_ms,
                      double save_index_ms) {
    size_t input = reader_metricas_input(leitura);
    size_t indexed = reader_metricas_indexed(leitura);
    printf("STATUS=%s\n", sucesso ? "OK" : "ERROR");
    printf("TREE=%s\n", config == NULL ? "unknown" : nome_arvore(config_get_tree(config)));
    printf("KEY=%s\n", config == NULL ? "" : config_get_key(config));
    printf("INPUT_RECORDS=%zu\n", input);
    printf("INDEXED_RECORDS=%zu\n", indexed);
    printf("DISTINCT_KEYS=%zu\n", estrutura_num_chaves(arvore));
    printf("TREE_HEIGHT=%d\n", estrutura_altura(arvore));
    printf("INSERT_COMPARISONS=%zu\n", estrutura_comparacoes(arvore));
    printf("ROTATIONS=%zu\n", estrutura_rotacoes(arvore));
    printf("RECOLORS=%zu\n", estrutura_recores(arvore));
    printf("BUILD_MS=%.3f\n", build_ms);
    printf("SAVE_INDEX_MS=%.3f\n", save_index_ms);
}

// Imprime as métricas exigidas para a busca simples ou complexa.
void report_busca(bool sucesso, const MetricasBusca *metricas) {
    printf("STATUS=%s\n", sucesso ? "OK" : "ERROR");
    printf("INDEX_COUNT=%zu\n", search_metricas_indices(metricas));
    printf("QUERY_KEYS=%zu\n", search_metricas_chaves(metricas));
    printf("SEARCH_COMPARISONS=%zu\n", search_metricas_comparacoes(metricas));
    printf("MATCHED_OFFSETS=%zu\n", search_metricas_offsets(metricas));
    printf("OUTPUT_RECORDS=%zu\n", search_metricas_saida(metricas));
    printf("LOAD_INDEX_MS=%.3f\n", search_metricas_load_ms(metricas));
    printf("SEARCH_MS=%.3f\n", search_metricas_search_ms(metricas));
    printf("FETCH_MS=%.3f\n", search_metricas_fetch_ms(metricas));
    printf("WRITE_MS=%.3f\n", search_metricas_write_ms(metricas));
    printf("TOTAL_MS=%.3f\n", search_metricas_total_ms(metricas));
}
