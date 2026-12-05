#include "busca.h"
#include <unistd.h>

#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    const char *base, *arquivo, *coluna, *indice, *consulta, *saida;
    ArvoreTipo estrutura;
    uint64_t limite;
} Opcoes;

/* A ajuda deixa claro o que acontece com o índice ao sair. */
static void ajuda(FILE *saida) {
    fputs("./trabalho --mode index --reader nasa|ancine --input base.csv "
          "--tree abb|avl|rubro_negra --key coluna [--index arvore.idx] [--limit N]\n"
          "./trabalho --mode search --reader nasa|ancine --input base.csv "
          "--index arvore.idx --query consultas.txt --output resultado.csv\n"
          "Sem --index na construção, a árvore fica só em memória.\n", saida);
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
        else if (strcmp(nome, "--index") == 0) campo = &op->indice;
        else if (strcmp(nome, "--query") == 0) campo = &op->consulta;
        else if (strcmp(nome, "--output") == 0) campo = &op->saida;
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
    if (modo && strcmp(modo, "search") == 0) {
        return op->base && op->arquivo && op->indice && op->consulta &&
               op->saida && !tipo && !op->coluna && !limite;
    }
    return !op->saida && !op->consulta && modo && strcmp(modo, "index") == 0 &&
           arvore_tipo(tipo, &op->estrutura) &&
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

/* Dois caminhos diferentes podem apontar para o mesmo arquivo.
 * Conferimos a identidade para proteger as entradas da execução. */
static bool mesmo_arquivo(const struct stat *destino, const char *entrada) {
    struct stat s;
    return stat(entrada, &s) != 0 ||
           (s.st_dev == destino->st_dev && s.st_ino == destino->st_ino);
}

/* O temporário fica junto ao destino. Só trocamos o arquivo antigo
 * pela versão completa depois que a escrita e o fechamento dão certo. */
static bool publicar(const Opcoes *op, Indice *idx, FILE *consulta, MedidasBusca *m) {
    const char *destino = consulta ? op->saida : op->indice;
    struct stat s;
    if (lstat(destino, &s) == 0) {
        if (!S_ISREG(s.st_mode) || mesmo_arquivo(&s, op->arquivo)) return false;
        if (consulta && (mesmo_arquivo(&s, op->indice) ||
                         mesmo_arquivo(&s, op->consulta))) return false;
    } else if (errno != ENOENT) return false;

    char *tmp = malloc(strlen(destino) + sizeof ".XXXXXX");
    if (!tmp) return false;
    strcpy(tmp, destino);
    strcat(tmp, ".XXXXXX");
    int fd = mkstemp(tmp);
    if (fd < 0) {
        free(tmp);
        return false;
    }
    FILE *arquivo = fdopen(fd, "wb");
    bool ok = false;
    if (arquivo) {
        ok = consulta ? buscar(idx, consulta, arquivo, m)
                      : indice_salvar(arquivo, op->base, idx);
        double inicio = agora_ms();
        if (fclose(arquivo) != 0) ok = false;
        if (m) m->escrita += agora_ms() - inicio;
        ok = ok && indice_atual(idx) && rename(tmp, destino) == 0;
    } else {
        close(fd);
    }
    if (!ok) remove(tmp);
    free(tmp);
    return ok;
}

/* Medimos a construção antes de abrir o arquivo de índice. Assim
 * o custo de gravar em disco aparece separado do custo da árvore. */
static bool indexar(const Opcoes *op) {
    Indice idx = {0};
    if (stat(op->arquivo, &idx.original) != 0) {
        perror(op->arquivo);
        return false;
    }
    idx.coluna = strdup(op->coluna);
    idx.leitor = leitor_abrir(op->base, op->arquivo, op->coluna);
    idx.arvore = arvore_criar(op->estrutura, leitor_comparador(idx.leitor));
    uint64_t lidos = 0;
    ArvoreMetricas m;
    double inicio = agora_ms();
    bool ok = idx.coluna && idx.arvore &&
              indice_atual(&idx) &&
              construir(idx.leitor, idx.arvore, op->limite, &lidos) &&
              arvore_metricas(idx.arvore, &m);
    double construida = agora_ms();
    if (ok && op->indice) ok = publicar(op, &idx, NULL, NULL);
    const char *nome = arvore_nome(idx.arvore);
    double salvar = op->indice ? agora_ms() - construida : 0;
    indice_fechar(&idx);
    if (!ok) {
        fputs("Falha na indexação. Confira a base, a coluna e o destino.\n", stderr);
        return false;
    }
    printf("STATUS=OK\nTREE=%s\nKEY=%s\n", nome, op->coluna);
    printf("INPUT_RECORDS=%" PRIu64 "\nINDEXED_RECORDS=%" PRIu64 "\n",
           lidos, m.registros_indexados);
    printf("DISTINCT_KEYS=%" PRIu64 "\nTREE_HEIGHT=%" PRId64 "\n",
           m.chaves_distintas, m.altura);
    printf("INSERT_COMPARISONS=%" PRIu64 "\n", m.comparacoes_insercao);
    printf("ROTATIONS=%" PRIu64 "\nRECOLORS=%" PRIu64 "\n",
           m.rotacoes, m.alteracoes_cor);
    printf("BUILD_MS=%.6f\nSAVE_INDEX_MS=%.6f\n", construida - inicio, salvar);
    return true;
}

/* Primeiro validamos o índice. Só então abrimos as consultas e
 * recuperamos os registros encontrados. O total inclui a ordenação. */
static bool pesquisar(const Opcoes *op) {
    double inicio = agora_ms();
    Indice idx = {0};
    FILE *arquivo = fopen(op->indice, "rb");
    bool ok = arquivo && indice_carregar(arquivo, op->base, op->arquivo, &idx);
    if (arquivo) fclose(arquivo);
    if (!ok) {
        fputs("Índice ilegível, danificado ou incompatível com a base.\n", stderr);
        indice_fechar(&idx);
        return false;
    }
    double carregado = agora_ms();
    MedidasBusca m = {0};
    ArvoreMetricas medidas;
    FILE *consulta = fopen(op->consulta, "rb");
    ok = consulta && publicar(op, &idx, consulta, &m) &&
         arvore_metricas(idx.arvore, &medidas);
    if (consulta) fclose(consulta);
    indice_fechar(&idx);
    if (!ok) {
        fputs("Falha na busca. Confira as consultas, a coluna e a saída.\n", stderr);
        return false;
    }
    double total = agora_ms() - inicio;
    printf("STATUS=OK\nINDEX_COUNT=1\nQUERY_KEYS=%" PRIu64 "\n", m.consultas);
    printf("SEARCH_COMPARISONS=%" PRIu64 "\n", medidas.comparacoes_busca);
    printf("MATCHED_OFFSETS=%" PRIu64 "\nOUTPUT_RECORDS=%" PRIu64 "\n",
           m.registros, m.registros);
    printf("LOAD_INDEX_MS=%.6f\nSEARCH_MS=%.6f\nFETCH_MS=%.6f\n"
           "WRITE_MS=%.6f\nTOTAL_MS=%.6f\n",
           carregado - inicio, m.busca, m.leitura, m.escrita, total);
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
    } else if (op.consulta ? pesquisar(&op) : indexar(&op)) {
        return EXIT_SUCCESS;
    }
    puts("STATUS=ERROR");
    return EXIT_FAILURE;
}
