#include "busca.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* O relógio monotônico mede intervalos mesmo se a hora local mudar. */
double agora_ms(void) {
    struct timespec t;
    if (clock_gettime(CLOCK_MONOTONIC, &t)) abort();
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

typedef struct {
    const ITEM **itens;
    size_t n, capacidade;
} Acertos;

/* Guardamos uma referência por acerto. Assim uma consulta repetida
 * não copia milhares de posições antes de eliminarmos a repetição. */
static bool anotar(Acertos *a, const ITEM *item) {
    if (a->n == a->capacidade) {
        if (a->capacidade > SIZE_MAX / sizeof *a->itens / 2) return false;
        size_t nova = a->capacidade ? a->capacidade * 2 : 8;
        const ITEM **vetor = realloc(a->itens, nova * sizeof *vetor);
        if (!vetor) return false;
        a->itens = vetor;
        a->capacidade = nova;
    }
    a->itens[a->n++] = item;
    return true;
}

/* Apenas os dois primeiros separadores são estruturais. O restante
 * é o valor exato, que pode conter espaços, barras ou ser vazio. */
static bool consultar(Indice *idx, FILE *arquivo, Acertos *a, MedidasBusca *m) {
    char *linha = NULL;
    size_t capacidade = 0;
    ssize_t n;
    bool ok = true;
    while ((n = getline(&linha, &capacidade, arquivo)) >= 0) {
        if (n && linha[n - 1] == '\n') linha[--n] = 0;
        if (n && linha[n - 1] == '\r') linha[--n] = 0;
        if (!n) continue;
        if (memchr(linha, 0, n) || strncmp(linha, "KEY|", 4)) {
            ok = false;
            break;
        }
        char *valor = strchr(linha + 4, '|');
        if (!valor) {
            ok = false;
            break;
        }
        *valor++ = 0;
        if (strcmp(linha + 4, idx->coluna)) {
            ok = false;
            break;
        }
        m->consultas++;
        double inicio = agora_ms();
        const ITEM *item = arvore_buscar(idx->arvore, valor);
        m->busca += agora_ms() - inicio;
        if (item && !anotar(a, item)) {
            ok = false;
            break;
        }
    }
    free(linha);
    return ok && feof(arquivo) && !ferror(arquivo);
}

/* O endereço serve apenas para agrupar referências ao mesmo item
 * durante esta execução. Ele nunca vai para o arquivo de índice. */
static int comparar_itens(const void *a, const void *b) {
    uintptr_t x = (uintptr_t)*(const ITEM *const *)a;
    uintptr_t y = (uintptr_t)*(const ITEM *const *)b;
    return (x > y) - (x < y);
}

/* Subtrair offsets grandes e converter para int poderia inverter a ordem. */
static int comparar_posicoes(const void *a, const void *b) {
    uint64_t x = *(const uint64_t *)a, y = *(const uint64_t *)b;
    return (x > y) - (x < y);
}

/* Agrupamos os itens antes de dimensionar o vetor. Depois ordenamos
 * as posições para recuperar os registros na ordem original do CSV. */
static bool reunir(Acertos *a, uint64_t **pos, size_t *total) {
    if (!a->n) return true;
    qsort(a->itens, a->n, sizeof *a->itens, comparar_itens);
    size_t unicos = 0;
    for (size_t i = 0; i < a->n; i++) {
        const ITEM *item = a->itens[i];
        if (unicos && item == a->itens[unicos - 1]) continue;
        a->itens[unicos++] = item;
        size_t n = item_quantidade_offsets(item);
        if (n > SIZE_MAX / sizeof **pos - *total) return false;
        *total += n;
    }
    *pos = malloc(*total * sizeof **pos);
    if (!*pos) return false;
    size_t k = 0;
    for (size_t i = 0; i < unicos; i++) {
        const ITEM *item = a->itens[i];
        for (size_t j = 0; j < item_quantidade_offsets(item); j++) {
            if (!item_offset(item, j, &(*pos)[k++])) return false;
        }
    }
    qsort(*pos, *total, sizeof **pos, comparar_posicoes);
    return true;
}

/* Só a posição identifica um registro. Duas linhas iguais em
 * posições diferentes precisam aparecer duas vezes na saída. */
bool buscar(Indice *idx, FILE *consultas, FILE *saida, MedidasBusca *m) {
    Acertos a = {0};
    uint64_t *pos = NULL;
    size_t total = 0;
    bool ok = consultar(idx, consultas, &a, m) && reunir(&a, &pos, &total);
    free(a.itens);
    double inicio = agora_ms();
    if (ok) ok = fputs(leitor_cabecalho(idx->leitor), saida) >= 0;
    m->escrita += agora_ms() - inicio;
    for (size_t i = 0; ok && i < total; i++) {
        if (i && pos[i] == pos[i - 1]) continue;
        const char *linha;
        inicio = agora_ms();
        ok = leitor_recuperar(idx->leitor, pos[i], &linha);
        double recuperada = agora_ms();
        m->leitura += recuperada - inicio;
        if (ok) ok = fputs(linha, saida) >= 0;
        m->escrita += agora_ms() - recuperada;
        if (ok) m->registros++;
    }
    free(pos);
    return ok;
}
