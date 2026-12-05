#include "item.h"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

struct item {
    char *chave;
    TipoChave tipo;
    long long *offsets;
    size_t quantidade;
    size_t capacidade;
};

// Duplica um texto sem depender de extensões fora do padrão C.
static char *texto_copiar(const char *texto) {
    if (texto == NULL) return NULL;
    size_t tamanho = strlen(texto) + 1;
    char *copia = malloc(tamanho);
    if (copia != NULL) memcpy(copia, texto, tamanho);
    return copia;
}

// Converte chaves numéricas; valores vazios são tratados separadamente.
static bool ler_numero(const char *texto, double *valor) {
    if (texto == NULL || valor == NULL || *texto == '\0') return false;

    // O ANCINE pode usar vírgula decimal porque seu delimitador é ';'.
    char *copia = NULL;
    const char *entrada = texto;
    if (strchr(texto, ',') != NULL && strchr(texto, '.') == NULL) {
        copia = texto_copiar(texto);
        if (copia == NULL) return false;
        for (char *p = copia; *p != '\0'; p++) if (*p == ',') *p = '.';
        entrada = copia;
    }

    char *fim = NULL;
    errno = 0;
    double numero = strtod(entrada, &fim);
    bool sucesso = fim != entrada && *fim == '\0' && errno != ERANGE && isfinite(numero);
    free(copia);
    if (!sucesso) return false;
    *valor = numero;
    return true;
}

// Interpreta os valores booleanos usados pelos dois datasets.
static bool ler_booleano(const char *texto, bool *valor) {
    if (texto == NULL || valor == NULL) return false;
    if (strcasecmp(texto, "true") == 0 || strcasecmp(texto, "sim") == 0 ||
        strcasecmp(texto, "yes") == 0 || strcmp(texto, "1") == 0) {
        *valor = true;
        return true;
    }
    if (strcasecmp(texto, "false") == 0 || strcasecmp(texto, "nao") == 0 ||
        strcmp(texto, "NÃO") == 0 || strcmp(texto, "Não") == 0 ||
        strcmp(texto, "não") == 0 ||
        strcasecmp(texto, "no") == 0 || strcmp(texto, "0") == 0) {
        *valor = false;
        return true;
    }
    return false;
}

// Compara chaves numéricas, booleanas ou textuais.
static int comparar_chaves(const char *a, const char *b, TipoChave tipo) {
    if (a == NULL) a = "";
    if (b == NULL) b = "";

    if (*a == '\0' || *b == '\0') {
        if (*a == '\0' && *b == '\0') return 0;
        return *a == '\0' ? -1 : 1;
    }

    if (tipo == CHAVE_NUMERO) {
        double x, y;
        bool valido_a = ler_numero(a, &x);
        bool valido_b = ler_numero(b, &y);
        if (valido_a && valido_b) {
            if (x < y) return -1;
            if (x > y) return 1;
            return 0;
        }
        if (valido_a != valido_b) return valido_a ? 1 : -1;
    } else if (tipo == CHAVE_BOOLEANO) {
        bool x, y;
        bool valido_a = ler_booleano(a, &x);
        bool valido_b = ler_booleano(b, &y);
        if (valido_a && valido_b) {
            if (x == y) return 0;
            return x ? 1 : -1;
        }
        if (valido_a != valido_b) return valido_a ? 1 : -1;
    }
    return strcmp(a, b);
}

// Cria um item de índice com uma chave e seu primeiro offset.
ITEM *item_criar(const char *chave, TipoChave tipo, long long offset) {
    if (chave == NULL || offset < 0 || tipo < CHAVE_TEXTO || tipo > CHAVE_BOOLEANO)
        return NULL;

    ITEM *novo = calloc(1, sizeof(*novo));
    if (novo == NULL) return NULL;

    novo->chave = texto_copiar(chave);
    novo->offsets = malloc(sizeof(*novo->offsets));
    if (novo->chave == NULL || novo->offsets == NULL) {
        free(novo->chave);
        free(novo->offsets);
        free(novo);
        return NULL;
    }

    novo->tipo = tipo;
    novo->offsets[0] = offset;
    novo->quantidade = 1;
    novo->capacidade = 1;
    return novo;
}

// Acrescenta outro registro à mesma chave, sem duplicar o nó da árvore.
bool item_adicionar_offset(ITEM *item, long long offset) {
    if (item == NULL || offset < 0) return false;
    if (item->quantidade == item->capacidade) {
        size_t nova_capacidade = item->capacidade == 0 ? 2 : item->capacidade * 2;
        if (nova_capacidade < item->capacidade ||
            nova_capacidade > SIZE_MAX / sizeof(*item->offsets)) return false;
        long long *novo = realloc(item->offsets,
                                  nova_capacidade * sizeof(*item->offsets));
        if (novo == NULL) return false;
        item->offsets = novo;
        item->capacidade = nova_capacidade;
    }
    item->offsets[item->quantidade++] = offset;
    return true;
}

// Compara a chave armazenada com um valor externo usando o tipo configurado.
int item_comparar(const ITEM *item, const char *chave) {
    if (item == NULL) return -1;
    return comparar_chaves(item->chave, chave, item->tipo);
}

// Acessores da chave e da coleção de offsets.
const char *item_get_chave(const ITEM *item) {
    return item == NULL ? NULL : item->chave;
}

// Retorna o tipo da chave armazenada.
TipoChave item_get_tipo(const ITEM *item) {
    return item == NULL ? CHAVE_TEXTO : item->tipo;
}

// Retorna quantos offsets pertencem à chave.
size_t item_num_offsets(const ITEM *item) {
    return item == NULL ? 0 : item->quantidade;
}

// Retorna o offset na posição solicitada.
long long item_get_offset(const ITEM *item, size_t indice) {
    if (item == NULL || indice >= item->quantidade) return -1;
    return item->offsets[indice];
}

// Libera a chave, os offsets e o próprio item.
void item_apagar(ITEM **item) {
    if (item == NULL || *item == NULL) return;
    free((*item)->chave);
    free((*item)->offsets);
    free(*item);
    *item = NULL;
}
