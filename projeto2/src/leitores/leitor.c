#include "leitor.h"

#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/types.h>

struct leitor_ {
    FILE *arquivo;
    char separador;
    char *cabecalho;
    char *linha;
    size_t capacidade;
    size_t coluna;
    size_t campos;
    ArvoreComparar comparar;
};

/* getline cresce com a maior linha encontrada e reaproveita esse espaço.
 * Um byte nulo no meio do CSV truncaria a chave e a cópia da linha. */
static LeitorResultado ler_linha(LEITOR *leitor) {
    ssize_t n = getline(&leitor->linha, &leitor->capacidade, leitor->arquivo);
    if (ferror(leitor->arquivo)) return LEITOR_ERRO;
    if (n < 0) return feof(leitor->arquivo) ? LEITOR_FIM : LEITOR_ERRO;
    return memchr(leitor->linha, 0, (size_t)n) ? LEITOR_ERRO : LEITOR_OK;
}

/* Lê um campo no próprio buffer. Dentro de aspas, o separador faz
 * parte do valor e duas aspas seguidas representam uma aspa literal.
 * Fora de um campo entre aspas, preservamos aspas internas de títulos. */
static bool separar_campo(char **cursor, char separador, char **campo) {
    char *p = *cursor;
    char *destino = p;
    *campo = p;

    if (*p == '"') {
        p++;
        while (*p) {
            if (*p == '"') {
                if (p[1] != '"') break;
                p++;
            }
            *destino++ = *p++;
        }
        if (*p != '"') return false;
        p++;
        if (*p && *p != separador) return false;
    } else {
        while (*p && *p != separador) p++;
        destino = p;
    }

    /* Guardamos o próximo endereço antes de apagar o separador.
     * Se a linha termina nele, ainda falta ler um último campo vazio. */
    *cursor = *p ? p + 1 : NULL;
    *destino = '\0';
    return true;
}

/* O cabeçalho e os registros seguem as mesmas regras. Na primeira
 * passagem guardamos a posição da coluna. Depois basta contar os
 * campos, sem procurar o nome novamente nem montar um registro inteiro. */
static bool interpretar(LEITOR *leitor, const char *nome, const char **chave) {
    char *cursor = leitor->linha;
    size_t n = strlen(cursor);
    if (n && cursor[n - 1] == '\n') cursor[--n] = '\0';
    if (n && cursor[n - 1] == '\r') cursor[--n] = '\0';
    if (nome && strncmp(cursor, "\xef\xbb\xbf", 3) == 0) cursor += 3;

    size_t quantidade = 0;
    const char *valor = NULL;
    while (cursor) {
        char *campo;
        if (!separar_campo(&cursor, leitor->separador, &campo)) return false;
        if (nome && strcmp(campo, nome) == 0) {
            if (valor) return false; /* Nome repetido seria ambíguo. */
            leitor->coluna = quantidade;
            valor = campo;
        } else if (!nome && quantidade == leitor->coluna) {
            valor = campo;
        }
        quantidade++;
    }

    if (!valor) return false;
    if (nome) leitor->campos = quantidade;
    if (quantidade != leitor->campos) return false;
    if (chave) *chave = valor;
    return true;
}

/* A NASA escreve True e False. As consultas do enunciado usam
 * minúsculas. Só nessas colunas ignoramos a diferença de caixa.
 * Nos demais campos preservamos a grafia, inclusive zeros iniciais. */
static ArvoreComparar escolher_comparador(bool nasa, const char *coluna) {
    if (nasa && (strcmp(coluna, "on_sentry_list") == 0 ||
                 strcmp(coluna, "is_past_event") == 0 ||
                 strcmp(coluna, "is_future_event") == 0)) {
        return strcasecmp;
    }
    return strcmp;
}

LEITOR *leitor_abrir(const char *base, const char *caminho, const char *coluna) {
    if (!base || !caminho || !coluna || !*coluna) return NULL;
    bool nasa = strcmp(base, "nasa") == 0;
    if (!nasa && strcmp(base, "ancine") != 0) return NULL;

    LEITOR *leitor = calloc(1, sizeof *leitor);
    if (!leitor) return NULL;
    leitor->separador = nasa ? ',' : ';';
    leitor->comparar = escolher_comparador(nasa, coluna);
    leitor->arquivo = fopen(caminho, "rb");
    if (!leitor->arquivo || ler_linha(leitor) != LEITOR_OK) {
        leitor_fechar(&leitor);
        return NULL;
    }

    /* A interpretação modifica o buffer. Salvamos antes o cabeçalho
     * exato que deverá aparecer no arquivo de saída. */
    leitor->cabecalho = strdup(leitor->linha);
    if (!leitor->cabecalho || !interpretar(leitor, coluna, NULL)) {
        leitor_fechar(&leitor);
        return NULL;
    }
    return leitor;
}

LeitorResultado leitor_proximo(LEITOR *leitor, const char **chave, uint64_t *offset) {
    if (!leitor || !chave || !offset) return LEITOR_ERRO;

    /* Depois de getline o cursor já aponta para o registro seguinte. */
    off_t inicio = ftello(leitor->arquivo);
    if (inicio < 0) return LEITOR_ERRO;
    LeitorResultado resultado = ler_linha(leitor);
    if (resultado != LEITOR_OK) return resultado;
    if (!interpretar(leitor, NULL, chave)) return LEITOR_ERRO;
    *offset = (uint64_t)inicio;
    return LEITOR_OK;
}

ArvoreComparar leitor_comparador(const LEITOR *leitor) {
    return leitor ? leitor->comparar : NULL;
}

const char *leitor_cabecalho(const LEITOR *leitor) {
    return leitor ? leitor->cabecalho : NULL;
}

bool leitor_recuperar(LEITOR *leitor, uint64_t offset, const char **linha) {
    if (!leitor || !linha || offset < strlen(leitor->cabecalho) ||
        offset > INT64_MAX) return false;

    /* Conferimos a quebra anterior para evitar devolver meia linha
     * caso o índice contenha uma posição incorreta. */
    if (fseeko(leitor->arquivo, (off_t)(offset - 1), SEEK_SET) != 0 ||
        fgetc(leitor->arquivo) != '\n') return false;
    if (ler_linha(leitor) != LEITOR_OK) return false;
    *linha = leitor->linha;
    return true;
}

void leitor_fechar(LEITOR **leitor) {
    if (!leitor || !*leitor) return;
    if ((*leitor)->arquivo) fclose((*leitor)->arquivo);
    free((*leitor)->cabecalho);
    free((*leitor)->linha);
    free(*leitor);
    *leitor = NULL;
}

/* Consultamos o arquivo aberto, mesmo que seu caminho tenha mudado. */
bool leitor_identificar(const LEITOR *leitor, struct stat *dados) {
    return fstat(fileno(leitor->arquivo), dados) == 0;
}
