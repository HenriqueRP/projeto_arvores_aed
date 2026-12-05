#include "leitor.h"

#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    const char *base, *arquivo, *coluna;
    uint64_t limite;
} Opcoes;

/* A ajuda deixa claro o que acontece com o índice ao sair. */
static void ajuda(FILE *saida) {
    fputs("Etapa 3: constrói a ABB em memória e a libera ao terminar.\n"
          "./trabalho --mode index --reader nasa|ancine --input arquivo.csv "
          "--tree abb --key coluna [--limit N]\n"
          "Sem limite ou com --limit 0, lê todos os registros.\n"
          "--index e --mode search estarão disponíveis na etapa 4.\n", saida);
}

/* As opções podem vir em qualquer ordem. Rejeitamos repetições para
 * evitar que um segundo argumento mude silenciosamente a escolha. */
static bool ler_opcoes(int argc, char **argv, Opcoes *op) {
    const char *modo = NULL, *tipo = NULL, *limite = NULL;
    for (int i = 1; i < argc; i += 2) {
        const char *nome = argv[i];
        const char **campo;
        if (strcmp(nome, "--mode") == 0) campo = &modo;
        else if (strcmp(nome, "--tree") == 0) campo = &tipo;
        else if (strcmp(nome, "--reader") == 0) campo = &op->base;
        else if (strcmp(nome, "--input") == 0) campo = &op->arquivo;
        else if (strcmp(nome, "--key") == 0) campo = &op->coluna;
        else if (strcmp(nome, "--limit") == 0) campo = &limite;
        else return false;
        if (*campo || i + 1 >= argc || !*argv[i + 1]) return false;
        *campo = argv[i + 1];
    }
    if (limite) {
        /* strtoumax aceita sinal. Aqui só fazem sentido dígitos. */
        if (strspn(limite, "0123456789") != strlen(limite)) return false;
        errno = 0;
        uintmax_t valor = strtoumax(limite, NULL, 10);
        if (errno || valor > UINT64_MAX) return false;
        op->limite = (uint64_t)valor;
    }
    return modo && strcmp(modo, "index") == 0 &&
           tipo && strcmp(tipo, "abb") == 0 &&
           op->base && op->arquivo && op->coluna;
}

/* Conferimos o limite antes de pedir outra linha. O leitor empresta
 * a chave e a árvore copia o texto se for a primeira ocorrência. */
static bool construir(LEITOR *leitor, ARVORE *arvore, uint64_t limite,
                      uint64_t *lidos) {
    while (!limite || *lidos < limite) {
        const char *chave;
        uint64_t offset;
        LeitorResultado resultado = leitor_proximo(leitor, &chave, &offset);
        if (resultado == LEITOR_FIM) break;
        if (resultado == LEITOR_ERRO) {
            fprintf(stderr, "Falha ao ler o registro %" PRIu64 ".\n", *lidos + 1);
            return false;
        }
        (*lidos)++;
        if (!arvore_inserir(arvore, chave, offset)) {
            fprintf(stderr, "Falha ao inserir o registro %" PRIu64 ".\n", *lidos);
            return false;
        }
    }
    return true;
}

/* BUILD_MS cobre a leitura dos registros e as inserções. O relógio
 * monotônico evita que ajustes no horário do sistema alterem a medida. */
static bool indexar(const Opcoes *op) {
    LEITOR *leitor = leitor_abrir(op->base, op->arquivo, op->coluna);
    if (!leitor) {
        fputs("Confira a base, o caminho do arquivo e o nome da coluna.\n", stderr);
        return false;
    }
    ARVORE *arvore = arvore_criar(ARVORE_ABB, leitor_comparador(leitor));
    struct timespec inicio, fim;
    uint64_t lidos = 0;
    ArvoreMetricas m;
    bool ok = arvore && clock_gettime(CLOCK_MONOTONIC, &inicio) == 0 &&
              construir(leitor, arvore, op->limite, &lidos) &&
              clock_gettime(CLOCK_MONOTONIC, &fim) == 0 &&
              arvore_metricas(arvore, &m);
    arvore_apagar(&arvore);
    leitor_fechar(&leitor);
    if (!ok) return false;

    double ms = (fim.tv_sec - inicio.tv_sec) * 1000.0 +
                (fim.tv_nsec - inicio.tv_nsec) / 1e6;
    printf("STATUS=OK\nTREE=abb\nKEY=%s\n", op->coluna);
    printf("INPUT_RECORDS=%" PRIu64 "\nINDEXED_RECORDS=%" PRIu64 "\n",
           lidos, m.registros_indexados);
    printf("DISTINCT_KEYS=%" PRIu64 "\nTREE_HEIGHT=%" PRId64 "\n",
           m.chaves_distintas, m.altura);
    printf("INSERT_COMPARISONS=%" PRIu64 "\n", m.comparacoes_insercao);
    printf("ROTATIONS=%" PRIu64 "\nRECOLORS=%" PRIu64 "\nBUILD_MS=%.3f\n",
           m.rotacoes, m.alteracoes_cor, ms);
    return true;
}

/* Uma execução incompleta devolve erro também ao terminal, para
 * que os scripts consigam distinguir falhas de medições válidas. */
int main(int argc, char **argv) {
    if (argc == 1 || (argc == 2 && strcmp(argv[1], "--help") == 0)) {
        ajuda(stdout);
        return EXIT_SUCCESS;
    }
    Opcoes op = {0};
    if (!ler_opcoes(argc, argv, &op)) {
        ajuda(stderr);
    } else if (indexar(&op)) {
        return EXIT_SUCCESS;
    }
    puts("STATUS=ERROR");
    return EXIT_FAILURE;
}
