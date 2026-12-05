#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <string.h>
#include <time.h>

#include "config.h"
#include "estrutura.h"
#include "reader.h"
#include "writer.h"
#include "search.h"
#include "report.h"

// Retorna o relógio monotônico em segundos.
static double marcar_tempo(void) {
    struct timespec instante;
    if (clock_gettime(CLOCK_MONOTONIC, &instante) != 0) return 0.0;
    return (double)instante.tv_sec + (double)instante.tv_nsec / 1000000000.0;
}

// Converte dois instantes monotônicos em milissegundos.
static double calcular_ms(double inicio, double fim) {
    return fim < inicio ? 0.0 : (fim - inicio) * 1000.0;
}

// Executa a construção e persistência de um índice.
static int executar_indexacao(const Config *config) {
    TipoChave tipo_chave = reader_tipo_chave(config_get_reader(config),
                                             config_get_key(config));
    Estrutura *arvore = estrutura_criar(config_get_tree(config), tipo_chave);
    if (arvore == NULL) {
        fprintf(stderr, "Main: nao foi possivel criar a arvore.\n");
        return 1;
    }

    MetricasIndexacao *leitura = reader_metricas_criar();
    if (leitura == NULL) {
        estrutura_apagar(&arvore);
        fprintf(stderr, "Main: nao foi possivel criar as metricas do reader.\n");
        return 1;
    }

    double inicio = marcar_tempo();
    bool sucesso = reader_indexar(arvore, config, leitura);
    double fim = marcar_tempo();
    double build_ms = calcular_ms(inicio, fim);
    double save_index_ms = 0.0;

    if (sucesso) {
        inicio = marcar_tempo();
        sucesso = writer_salvar_indice(arvore, config);
        fim = marcar_tempo();
        save_index_ms = calcular_ms(inicio, fim);
        if (!sucesso) fprintf(stderr, "Writer: falha ao salvar o indice.\n");
    }

    report_indexacao(sucesso, config, leitura, arvore,
                     build_ms, save_index_ms);
    reader_metricas_apagar(&leitura);
    estrutura_apagar(&arvore);
    return sucesso ? 0 : 1;
}

// Executa a busca com um ou mais índices previamente persistidos.
static int executar_busca(const Config *config) {
    MetricasBusca *metricas = search_metricas_criar();
    if (metricas == NULL) {
        fprintf(stderr, "Main: nao foi possivel criar as metricas da busca.\n");
        return 1;
    }

    ResultadoSearch resultado = search_executar(config, metricas);
    bool sucesso = resultado == SEARCH_OK;
    if (!sucesso)
        fprintf(stderr, "Search: operacao interrompida (codigo %d).\n", (int)resultado);
    report_busca(sucesso, metricas);
    search_metricas_apagar(&metricas);
    return sucesso ? 0 : 1;
}

// Interpreta a linha de comando e despacha o modo solicitado.
int main(int argc, char **argv) {
    Config *config = config_criar(argc, argv);
    if (config == NULL) return 1;

    int resultado;
    if (config_get_modo(config) == MODO_INDEXAR)
        resultado = executar_indexacao(config);
    else
        resultado = executar_busca(config);

    config_apagar(&config);
    return resultado;
}
