#include "reader.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "reader_nasa.h"
#include "reader_ancine.h"

// A definicao fica somente neste arquivo; os leitores usam os acessores.
struct metricas_indexacao {
    size_t input_records;
    size_t indexed_records;
};

// Cria o contador de registros lidos e efetivamente indexados.
MetricasIndexacao *reader_metricas_criar(void) {
    return calloc(1, sizeof(MetricasIndexacao));
}

// Libera as metricas sem alterar os dados ou a arvore.
void reader_metricas_apagar(MetricasIndexacao **metricas) {
    if (metricas == NULL || *metricas == NULL) return;
    free(*metricas);
    *metricas = NULL;
}

// Zera os contadores antes de uma nova indexacao.
void reader_metricas_resetar(MetricasIndexacao *metricas) {
    if (metricas == NULL) return;
    metricas->input_records = 0;
    metricas->indexed_records = 0;
}

// Retorna a quantidade de registros de dados lidos.
size_t reader_metricas_input(const MetricasIndexacao *metricas) {
    return metricas == NULL ? 0 : metricas->input_records;
}

// Retorna a quantidade de registros associados a offsets na arvore.
size_t reader_metricas_indexed(const MetricasIndexacao *metricas) {
    return metricas == NULL ? 0 : metricas->indexed_records;
}

// Incrementa o contador de registros lidos do arquivo.
void reader_metricas_inc_input(MetricasIndexacao *metricas) {
    if (metricas != NULL) metricas->input_records++;
}

// Incrementa o contador de registros indexados com sucesso.
void reader_metricas_inc_indexed(MetricasIndexacao *metricas) {
    if (metricas != NULL) metricas->indexed_records++;
}

// Seleciona o reader especifico sem expor os detalhes de cada dataset.
bool reader_indexar(Estrutura *arvore, const Config *config,
                    MetricasIndexacao *metricas) {
    if (arvore == NULL || config == NULL || metricas == NULL) return false;

    reader_metricas_resetar(metricas);
    const char *reader = config_get_reader(config);
    if (reader == NULL) return false;

    if (strcmp(reader, "nasa") == 0)
        return reader_nasa_indexar(arvore, config, metricas);
    if (strcmp(reader, "ancine") == 0)
        return reader_ancine_indexar(arvore, config, metricas);

    fprintf(stderr, "Reader: dataset desconhecido '%s'.\n", reader);
    return false;
}

// Compara nomes de coluna sem depender de maiusculas ou minusculas.
static bool coluna_igual(const char *a, const char *b) {
    if (a == NULL || b == NULL) return false;
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b))
            return false;
        a++;
        b++;
    }
    return *a == '\0' && *b == '\0';
}

// Define os tipos numericos e booleanos dos dois esquemas de dados.
TipoChave reader_tipo_chave(const char *reader, const char *coluna) {
    if (reader == NULL || coluna == NULL) return CHAVE_TEXTO;

    if (strcmp(reader, "nasa") == 0) {
        const char *numericas[] = {
            "year", "month", "distance_au", "velocity_km_s",
            "absolute_magnitude", "days_until_approach", "risk_score",
            "panic_level", "sentry_impact_prob", "sentry_torino_scale",
            "sentry_palermo_scale", "sentry_diameter_km"
        };
        const char *booleanas[] = {
            "is_past_event", "is_future_event", "on_sentry_list"
        };
        for (size_t i = 0; i < sizeof(numericas) / sizeof(numericas[0]); i++)
            if (strcmp(coluna, numericas[i]) == 0) return CHAVE_NUMERO;
        for (size_t i = 0; i < sizeof(booleanas) / sizeof(booleanas[0]); i++)
            if (strcmp(coluna, booleanas[i]) == 0) return CHAVE_BOOLEANO;
    } else if (strcmp(reader, "ancine") == 0) {
        const char *numericas[] = {
            "DURACAO_TOTAL_MINUTOS", "QUANTIDADE_EPISODIOS",
            "ANO_PRODUCAO_INICIAL", "ANO_PRODUCAO_FINAL"
        };
        for (size_t i = 0; i < sizeof(numericas) / sizeof(numericas[0]); i++)
            if (coluna_igual(coluna, numericas[i])) return CHAVE_NUMERO;
        if (coluna_igual(coluna, "COPRODUCAO_INTERNACIONAL"))
            return CHAVE_BOOLEANO;
    }
    return CHAVE_TEXTO;
}

// Retorna o delimitador original de cada arquivo CSV.
char reader_delimitador(const char *reader) {
    if (reader == NULL) return '\0';
    if (strcmp(reader, "nasa") == 0) return ',';
    if (strcmp(reader, "ancine") == 0) return ';';
    return '\0';
}
