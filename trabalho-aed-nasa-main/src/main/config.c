#include "config.h"

#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

struct config_ {
    ModoExecucao modo;
    const char *reader;
    const char *input;
    const char *tree_nome;
    TipoArvore tree;
    const char *key;
    const char *query;
    const char *output;
    const char **indices;
    size_t n_indices;
    int limit;
};

// Converte o nome informado para um dos três tipos de árvore.
static bool interpretar_arvore(const char *nome, TipoArvore *tipo) {
    if (nome == NULL || tipo == NULL) return false;
    if (strcmp(nome, "abb") == 0) *tipo = ARVORE_ABB;
    else if (strcmp(nome, "avl") == 0) *tipo = ARVORE_AVL;
    else if (strcmp(nome, "rubro_negra") == 0 || strcmp(nome, "rb") == 0)
        *tipo = ARVORE_RUBRO_NEGRA;
    else return false;
    return true;
}

// Converte um inteiro não negativo, usado pelo limite opcional.
static bool inteiro_nao_negativo(const char *texto, int *valor) {
    if (texto == NULL || valor == NULL || *texto == '\0') return false;
    char *fim = NULL;
    errno = 0;
    long numero = strtol(texto, &fim, 10);
    if (fim == texto || *fim != '\0' || errno == ERANGE ||
        numero < 0 || numero > INT_MAX) return false;
    *valor = (int)numero;
    return true;
}

// Exibe a forma aceita pela linha de comando em caso de erro.
static void config_uso(const char *programa) {
    fprintf(stderr,
        "Uso:\n"
        "  %s --mode index --reader nasa|ancine --input CSV --tree abb|avl|rubro_negra --key COLUNA --index ARQUIVO [--limit N]\n"
        "  %s --mode search --reader nasa|ancine --input CSV --index ARQUIVO [--index ARQUIVO ...] --query CONSULTAS --output CSV\n",
        programa == NULL ? "./trabalho" : programa,
        programa == NULL ? "./trabalho" : programa);
}

// Valida os argumentos e monta a configuracao dos dois modos do projeto.
Config *config_criar(int argc, char **argv) {
    if (argc < 2 || argv == NULL) {
        config_uso(argv == NULL ? NULL : argv[0]);
        return NULL;
    }

    Config *config = calloc(1, sizeof(*config));
    if (config == NULL) return NULL;
    config->indices = calloc((size_t)argc, sizeof(*config->indices));
    if (config->indices == NULL) { free(config); return NULL; }
    config->limit = 0;

    bool tem_modo = false;
    bool tem_reader = false;
    bool tem_input = false;
    bool tem_tree = false;
    bool tem_key = false;
    bool tem_query = false;
    bool tem_output = false;

    for (int i = 1; i < argc; i++) {
        const char *opcao = argv[i];
        if (opcao == NULL || i + 1 >= argc || argv[i + 1] == NULL) goto erro;
        const char *valor = argv[++i];

        if (strcmp(opcao, "--mode") == 0) {
            if (tem_modo) goto erro;
            if (strcmp(valor, "index") == 0) config->modo = MODO_INDEXAR;
            else if (strcmp(valor, "search") == 0) config->modo = MODO_BUSCAR;
            else goto erro;
            tem_modo = true;
        } else if (strcmp(opcao, "--reader") == 0) {
            if (tem_reader) goto erro;
            if (strcmp(valor, "nasa") != 0 && strcmp(valor, "ancine") != 0) goto erro;
            config->reader = valor;
            tem_reader = true;
        } else if (strcmp(opcao, "--input") == 0) {
            if (tem_input) goto erro;
            config->input = valor;
            tem_input = true;
        } else if (strcmp(opcao, "--tree") == 0) {
            if (tem_tree || !interpretar_arvore(valor, &config->tree)) goto erro;
            config->tree_nome = valor;
            tem_tree = true;
        } else if (strcmp(opcao, "--key") == 0) {
            if (tem_key) goto erro;
            config->key = valor;
            tem_key = true;
        } else if (strcmp(opcao, "--index") == 0) {
            config->indices[config->n_indices++] = valor;
        } else if (strcmp(opcao, "--query") == 0) {
            if (tem_query) goto erro;
            config->query = valor;
            tem_query = true;
        } else if (strcmp(opcao, "--output") == 0) {
            if (tem_output) goto erro;
            config->output = valor;
            tem_output = true;
        } else if (strcmp(opcao, "--limit") == 0) {
            if (!inteiro_nao_negativo(valor, &config->limit)) goto erro;
        } else {
            goto erro;
        }
    }

    if (!tem_modo || !tem_reader || !tem_input || config->n_indices == 0)
        goto erro;

    if (config->modo == MODO_INDEXAR) {
        if (!tem_tree || !tem_key || config->n_indices != 1 ||
            tem_query || tem_output) goto erro;
    } else {
        if (!tem_query || !tem_output || tem_tree || tem_key) goto erro;
    }

    return config;

erro:
    config_uso(argv[0]);
    free(config->indices);
    free(config);
    return NULL;
}

// Acessores da configuracao.
ModoExecucao config_get_modo(const Config *config) { return config ? config->modo : MODO_INDEXAR; }
const char *config_get_reader(const Config *config) { return config ? config->reader : NULL; }
const char *config_get_input(const Config *config) { return config ? config->input : NULL; }
const char *config_get_tree_nome(const Config *config) { return config ? config->tree_nome : NULL; }
TipoArvore config_get_tree(const Config *config) { return config ? config->tree : ARVORE_ABB; }
const char *config_get_key(const Config *config) { return config ? config->key : NULL; }
const char *config_get_query(const Config *config) { return config ? config->query : NULL; }
const char *config_get_output(const Config *config) { return config ? config->output : NULL; }
size_t config_num_indices(const Config *config) { return config ? config->n_indices : 0; }
const char *config_get_index(const Config *config, size_t indice) {
    if (config == NULL || indice >= config->n_indices) return NULL;
    return config->indices[indice];
}
int config_get_limit(const Config *config) { return config ? config->limit : 0; }

// Libera o vetor interno de índices e a configuracao.
void config_apagar(Config **config) {
    if (config == NULL || *config == NULL) return;
    free((*config)->indices);
    free(*config);
    *config = NULL;
}
