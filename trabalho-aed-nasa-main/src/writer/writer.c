#define _POSIX_C_SOURCE 200809L
#include "writer.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include "arvore.h"

#define INDICE_MAGIC "AEDIDX2\0"
#define INDICE_VERSION 2u

struct indice_arquivo_ {
    Estrutura *arvore;
    char *coluna;
};

typedef struct {
    uint32_t versao;
    uint32_t tipo_arvore;
    uint32_t tipo_chave;
    uint32_t tamanho_reader;
    uint32_t tamanho_coluna;
    uint32_t tamanho_caminho;
    uint64_t tamanho_arquivo;
    uint64_t hash_cabecalho;
    int64_t mtime_segundos;
    int64_t mtime_nanos;
} MetadadosIndice;

// Marca tempo monotônico para separar leitura e escrita de registros.
static double agora_segundos(void) {
    struct timespec tempo;
    if (clock_gettime(CLOCK_MONOTONIC, &tempo) != 0) return 0.0;
    return (double)tempo.tv_sec + (double)tempo.tv_nsec / 1000000000.0;
}

// Calcula hash FNV-1a do cabeçalho para detectar alterações no esquema.
static uint64_t hash_cabecalho(const char *texto) {
    uint64_t hash = UINT64_C(14695981039346656037);
    for (const unsigned char *p = (const unsigned char *)texto; *p != 0; p++) {
        hash ^= (uint64_t)*p;
        hash *= UINT64_C(1099511628211);
    }
    return hash;
}

// Lê o cabeçalho e coleta tamanho, modificação e hash do arquivo de dados.
static bool obter_metadados(const char *caminho, uint64_t *tamanho,
                            int64_t *segundos, int64_t *nanos,
                            uint64_t *hash) {
    if (caminho == NULL || tamanho == NULL || segundos == NULL ||
        nanos == NULL || hash == NULL) return false;

    struct stat estado;
    if (stat(caminho, &estado) != 0 || estado.st_size < 0) return false;
    *tamanho = (uint64_t)estado.st_size;
#if defined(__APPLE__)
    *segundos = (int64_t)estado.st_mtimespec.tv_sec;
    *nanos = (int64_t)estado.st_mtimespec.tv_nsec;
#else
    *segundos = (int64_t)estado.st_mtim.tv_sec;
    *nanos = (int64_t)estado.st_mtim.tv_nsec;
#endif

    FILE *arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) return false;
    char *linha = NULL;
    size_t capacidade = 0;
    ssize_t lidos = getline(&linha, &capacidade, arquivo);
    bool sucesso = lidos >= 0;
    if (sucesso) *hash = hash_cabecalho(linha);
    free(linha);
    fclose(arquivo);
    return sucesso;
}

// Cria recursivamente os diretórios que antecedem o nome do arquivo.
static bool criar_diretorios(const char *caminho) {
    if (caminho == NULL) return false;
    char *copia = malloc(strlen(caminho) + 1);
    if (copia == NULL) return false;
    strcpy(copia, caminho);

    for (char *p = copia + 1; *p != '\0'; p++) {
        if (*p == '/') {
            *p = '\0';
            if (mkdir(copia, 0775) != 0 && access(copia, F_OK) != 0) {
                free(copia);
                return false;
            }
            *p = '/';
        }
    }
    free(copia);
    return true;
}

// Detecta caminhos iguais e aliases físicos do mesmo arquivo.
static bool mesmo_arquivo(const char *a, const char *b) {
    if (a == NULL || b == NULL) return false;
    if (strcmp(a, b) == 0) return true;
    struct stat estado_a, estado_b;
    if (stat(a, &estado_a) == 0 && stat(b, &estado_b) == 0)
        return estado_a.st_dev == estado_b.st_dev && estado_a.st_ino == estado_b.st_ino;
    return false;
}

// Grava os campos do cabeçalho do índice sem persistir padding de struct.
static bool salvar_metadados(FILE *arquivo, const MetadadosIndice *m) {
    return fwrite(&m->versao, sizeof(m->versao), 1, arquivo) == 1 &&
           fwrite(&m->tipo_arvore, sizeof(m->tipo_arvore), 1, arquivo) == 1 &&
           fwrite(&m->tipo_chave, sizeof(m->tipo_chave), 1, arquivo) == 1 &&
           fwrite(&m->tamanho_reader, sizeof(m->tamanho_reader), 1, arquivo) == 1 &&
           fwrite(&m->tamanho_coluna, sizeof(m->tamanho_coluna), 1, arquivo) == 1 &&
           fwrite(&m->tamanho_caminho, sizeof(m->tamanho_caminho), 1, arquivo) == 1 &&
           fwrite(&m->tamanho_arquivo, sizeof(m->tamanho_arquivo), 1, arquivo) == 1 &&
           fwrite(&m->hash_cabecalho, sizeof(m->hash_cabecalho), 1, arquivo) == 1 &&
           fwrite(&m->mtime_segundos, sizeof(m->mtime_segundos), 1, arquivo) == 1 &&
           fwrite(&m->mtime_nanos, sizeof(m->mtime_nanos), 1, arquivo) == 1;
}

// Lê o cabeçalho do índice na mesma sequência em que foi gravado.
static bool ler_metadados(FILE *arquivo, MetadadosIndice *m) {
    return fread(&m->versao, sizeof(m->versao), 1, arquivo) == 1 &&
           fread(&m->tipo_arvore, sizeof(m->tipo_arvore), 1, arquivo) == 1 &&
           fread(&m->tipo_chave, sizeof(m->tipo_chave), 1, arquivo) == 1 &&
           fread(&m->tamanho_reader, sizeof(m->tamanho_reader), 1, arquivo) == 1 &&
           fread(&m->tamanho_coluna, sizeof(m->tamanho_coluna), 1, arquivo) == 1 &&
           fread(&m->tamanho_caminho, sizeof(m->tamanho_caminho), 1, arquivo) == 1 &&
           fread(&m->tamanho_arquivo, sizeof(m->tamanho_arquivo), 1, arquivo) == 1 &&
           fread(&m->hash_cabecalho, sizeof(m->hash_cabecalho), 1, arquivo) == 1 &&
           fread(&m->mtime_segundos, sizeof(m->mtime_segundos), 1, arquivo) == 1 &&
           fread(&m->mtime_nanos, sizeof(m->mtime_nanos), 1, arquivo) == 1;
}

// Grava um índice binário completo com identificação do dataset de origem.
bool writer_salvar_indice(const Estrutura *arvore, const Config *config) {
    if (arvore == NULL || config == NULL) return false;
    const char *caminho_indice = config_get_index(config, 0);
    const char *caminho_dados = config_get_input(config);
    const char *reader = config_get_reader(config);
    const char *coluna = config_get_key(config);
    if (caminho_indice == NULL || caminho_dados == NULL ||
        reader == NULL || coluna == NULL) return false;

    MetadadosIndice metadados = {0};
    metadados.versao = INDICE_VERSION;
    metadados.tipo_arvore = (uint32_t)estrutura_tipo(arvore);
    metadados.tipo_chave = (uint32_t)estrutura_tipo_chave(arvore);
    metadados.tamanho_reader = (uint32_t)strlen(reader);
    metadados.tamanho_coluna = (uint32_t)strlen(coluna);
    metadados.tamanho_caminho = (uint32_t)strlen(caminho_dados);
    if (metadados.tamanho_reader == 0 || metadados.tamanho_coluna == 0 ||
        metadados.tamanho_caminho == 0 || mesmo_arquivo(caminho_indice, caminho_dados) ||
        !obter_metadados(caminho_dados, &metadados.tamanho_arquivo,
                         &metadados.mtime_segundos, &metadados.mtime_nanos,
                         &metadados.hash_cabecalho)) return false;

    if (!criar_diretorios(caminho_indice)) return false;
    FILE *arquivo = fopen(caminho_indice, "wb");
    if (arquivo == NULL) {
        perror("Writer: nao foi possivel criar o arquivo de indice");
        return false;
    }

    bool sucesso = fwrite(INDICE_MAGIC, 1, sizeof(INDICE_MAGIC), arquivo) ==
                   sizeof(INDICE_MAGIC) &&
                   salvar_metadados(arquivo, &metadados) &&
                   fwrite(reader, 1, metadados.tamanho_reader, arquivo) ==
                   metadados.tamanho_reader &&
                   fwrite(coluna, 1, metadados.tamanho_coluna, arquivo) ==
                   metadados.tamanho_coluna &&
                   fwrite(caminho_dados, 1, metadados.tamanho_caminho, arquivo) ==
                   metadados.tamanho_caminho &&
                   estrutura_salvar(arvore, arquivo);
    if (fclose(arquivo) != 0) sucesso = false;
    if (!sucesso) remove(caminho_indice);
    return sucesso;
}

// Lê uma string de tamanho validado e acrescenta o terminador nulo.
static char *ler_texto(FILE *arquivo, uint32_t tamanho) {
    if (tamanho == 0 || tamanho > 1024 * 1024) return NULL;
    char *texto = malloc((size_t)tamanho + 1);
    if (texto == NULL) return NULL;
    if (fread(texto, 1, tamanho, arquivo) != tamanho) {
        free(texto);
        return NULL;
    }
    texto[tamanho] = '\0';
    return texto;
}

// Carrega um índice e verifica sua compatibilidade com dataset e reader.
IndiceArquivo *writer_carregar_indice(const char *caminho, const char *reader,
                                      const char *input) {
    if (caminho == NULL || reader == NULL || input == NULL) return NULL;
    FILE *arquivo = fopen(caminho, "rb");
    if (arquivo == NULL) {
        perror("Writer: nao foi possivel abrir o indice");
        return NULL;
    }

    char magic[sizeof(INDICE_MAGIC)];
    MetadadosIndice metadados;
    bool lido = fread(magic, 1, sizeof(magic), arquivo) == sizeof(magic) &&
                memcmp(magic, INDICE_MAGIC, sizeof(magic)) == 0 &&
                ler_metadados(arquivo, &metadados);
    if (!lido || metadados.versao != INDICE_VERSION ||
        metadados.tipo_arvore > ARVORE_RUBRO_NEGRA ||
        metadados.tipo_chave > CHAVE_BOOLEANO) {
        fclose(arquivo);
        fprintf(stderr, "Writer: formato de indice invalido: %s\n", caminho);
        return NULL;
    }

    char *reader_indice = ler_texto(arquivo, metadados.tamanho_reader);
    char *coluna = ler_texto(arquivo, metadados.tamanho_coluna);
    char *caminho_dados = ler_texto(arquivo, metadados.tamanho_caminho);
    if (reader_indice == NULL || coluna == NULL || caminho_dados == NULL) {
        free(reader_indice); free(coluna); free(caminho_dados);
        fclose(arquivo);
        return NULL;
    }

    uint64_t tamanho_atual = 0, hash_atual = 0;
    int64_t mtime_segundos = 0, mtime_nanos = 0;
    bool compativel = strcmp(reader_indice, reader) == 0 &&
                      strcmp(caminho_dados, input) == 0 &&
                      obter_metadados(input, &tamanho_atual, &mtime_segundos,
                                      &mtime_nanos, &hash_atual) &&
                      tamanho_atual == metadados.tamanho_arquivo &&
                      mtime_segundos == metadados.mtime_segundos &&
                      mtime_nanos == metadados.mtime_nanos &&
                      hash_atual == metadados.hash_cabecalho;
    free(reader_indice);
    free(caminho_dados);

    if (!compativel) {
        fprintf(stderr,
                "Writer: indice '%s' incompativel com o reader ou arquivo de dados atual.\n",
                caminho);
        free(coluna);
        fclose(arquivo);
        return NULL;
    }

    Estrutura *arvore = estrutura_carregar(
        arquivo, (TipoArvore)metadados.tipo_arvore,
        (TipoChave)metadados.tipo_chave);
    fclose(arquivo);
    if (arvore == NULL) {
        free(coluna);
        fprintf(stderr, "Writer: nao foi possivel reconstruir a arvore de '%s'.\n", caminho);
        return NULL;
    }

    IndiceArquivo *indice = malloc(sizeof(*indice));
    if (indice == NULL) {
        estrutura_apagar(&arvore);
        free(coluna);
        return NULL;
    }
    indice->arvore = arvore;
    indice->coluna = coluna;
    return indice;
}

// Acessores do índice carregado.
Estrutura *writer_indice_arvore(const IndiceArquivo *indice) {
    return indice == NULL ? NULL : indice->arvore;
}
const char *writer_indice_coluna(const IndiceArquivo *indice) {
    return indice == NULL ? NULL : indice->coluna;
}

// Libera o índice carregado e a árvore reconstruída.
void writer_indice_apagar(IndiceArquivo **indice) {
    if (indice == NULL || *indice == NULL) return;
    estrutura_apagar(&(*indice)->arvore);
    free((*indice)->coluna);
    free(*indice);
    *indice = NULL;
}

// Exporta os registros diretamente dos offsets físicos, sem varrer a base.
bool writer_exportar_offsets(const char *input, const char *output,
                             const char *query_path,
                             const char *const *indices, size_t n_indices,
                             const long long *offsets, size_t quantidade,
                             double *fetch_ms, double *write_ms,
                             size_t *n_escritos) {
    if (fetch_ms != NULL) *fetch_ms = 0.0;
    if (write_ms != NULL) *write_ms = 0.0;
    if (n_escritos != NULL) *n_escritos = 0;
    if (input == NULL || output == NULL ||
        (quantidade > 0 && offsets == NULL)) return false;

    if (mesmo_arquivo(input, output) || mesmo_arquivo(query_path, output)) {
        fprintf(stderr, "Writer: --output nao pode sobrescrever --input ou --query.\n");
        return false;
    }
    for (size_t i = 0; i < n_indices; i++) {
        if (indices != NULL && indices[i] != NULL && mesmo_arquivo(indices[i], output)) {
            fprintf(stderr, "Writer: --output nao pode sobrescrever um arquivo de indice.\n");
            return false;
        }
    }

    FILE *entrada = fopen(input, "rb");
    if (entrada == NULL) { perror("Writer: falha ao abrir dataset"); return false; }
    if (!criar_diretorios(output)) { fclose(entrada); return false; }
    FILE *saida = fopen(output, "wb");
    if (saida == NULL) { perror("Writer: falha ao criar CSV de saida"); fclose(entrada); return false; }

    char *linha = NULL;
    size_t capacidade = 0;
    double inicio = agora_segundos();
    ssize_t lidos = getline(&linha, &capacidade, entrada);
    double fim = agora_segundos();
    if (fetch_ms != NULL) *fetch_ms += (fim - inicio) * 1000.0;
    if (lidos < 0) {
        free(linha); fclose(entrada); fclose(saida); remove(output); return false;
    }

    inicio = agora_segundos();
    bool sucesso = fwrite(linha, 1, (size_t)lidos, saida) == (size_t)lidos;
    fim = agora_segundos();
    if (write_ms != NULL) *write_ms += (fim - inicio) * 1000.0;

    for (size_t i = 0; sucesso && i < quantidade; i++) {
        inicio = agora_segundos();
        sucesso = fseeko(entrada, (off_t)offsets[i], SEEK_SET) == 0;
        if (sucesso) {
            lidos = getline(&linha, &capacidade, entrada);
            sucesso = lidos >= 0;
        }
        fim = agora_segundos();
        if (fetch_ms != NULL) *fetch_ms += (fim - inicio) * 1000.0;
        if (!sucesso) break;

        inicio = agora_segundos();
        sucesso = fwrite(linha, 1, (size_t)lidos, saida) == (size_t)lidos;
        fim = agora_segundos();
        if (write_ms != NULL) *write_ms += (fim - inicio) * 1000.0;
        if (sucesso && n_escritos != NULL) (*n_escritos)++;
    }

    free(linha);
    if (ferror(entrada) || ferror(saida)) sucesso = false;
    if (fclose(entrada) != 0) sucesso = false;
    if (fclose(saida) != 0) sucesso = false;
    if (!sucesso) remove(output);
    return sucesso;
}
