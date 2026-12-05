#include "indice.h"
#include <stdlib.h>
#include <string.h>

#define INICIO_FNV UINT64_C(14695981039346656037)
#define CAMPOS 7

/* Identidade local e datas com nanossegundos. A data de mudança
 * também ajuda a detectar edições que preservam tamanho e mtime. */
static void identidade(const struct stat *s, uint64_t valores[CAMPOS]) {
    valores[0] = s->st_dev;
    valores[1] = s->st_ino;
    valores[2] = s->st_size;
    valores[3] = s->st_mtim.tv_sec;
    valores[4] = s->st_mtim.tv_nsec;
    valores[5] = s->st_ctim.tv_sec;
    valores[6] = s->st_ctim.tv_nsec;
}

/* Antes de publicar o resultado, conferimos se o CSV mudou
 * enquanto o programa trabalhava. */
bool indice_atual(const Indice *idx) {
    struct stat agora;
    uint64_t antes[CAMPOS], depois[CAMPOS];
    if (!leitor_identificar(idx->leitor, &agora)) return false;
    identidade(&idx->original, antes);
    identidade(&agora, depois);
    return memcmp(antes, depois, sizeof antes) == 0;
}

/* O tipo registra a regra de igualdade adotada pelo leitor. */
static const char *tipo(const Indice *idx) {
    return leitor_comparador(idx->leitor) == strcmp ? "texto" : "booleano";
}

/* O cabeçalho precede a árvore. O último número confere todos os
 * bytes anteriores, incluindo os marcadores de filhos vazios. */
bool indice_salvar(FILE *arquivo, const char *base, const Indice *idx) {
    Fluxo f = {arquivo, INICIO_FNV};
    if (!escrever_texto(&f, "AED1") || !escrever_texto(&f, arvore_nome(idx->arvore)) ||
        !escrever_texto(&f, base) || !escrever_texto(&f, idx->coluna) ||
        !escrever_texto(&f, tipo(idx))) return false;
    uint64_t valores[CAMPOS];
    identidade(&idx->original, valores);
    for (size_t i = 0; i < CAMPOS; i++) {
        if (!escrever_numero(&f, valores[i])) return false;
    }
    return arvore_salvar(idx->arvore, &f) && escrever_numero(&f, f.assinatura);
}

/* Descarta o texto temporário logo após comparar o campo. */
static bool conferir(Fluxo *f, const char *esperado) {
    char *texto = ler_texto(f);
    bool igual = texto && strcmp(texto, esperado) == 0;
    free(texto);
    return igual;
}

/* Comece com um Indice zerado. Mesmo em caso de erro, indice_fechar
 * libera tudo o que já tiver sido carregado. */
bool indice_carregar(FILE *arquivo, const char *base, const char *csv, Indice *idx) {
    Fluxo f = {arquivo, INICIO_FNV};
    if (!conferir(&f, "AED1")) return false;
    char *nome = ler_texto(&f);
    ArvoreTipo estrutura;
    bool conhecida = arvore_tipo(nome, &estrutura);
    free(nome);
    if (!conhecida || !conferir(&f, base))
        return false;
    idx->coluna = ler_texto(&f);
    idx->leitor = leitor_abrir(base, csv, idx->coluna);
    if (!idx->leitor || !conferir(&f, tipo(idx)) ||
        !leitor_identificar(idx->leitor, &idx->original)) return false;
    uint64_t valores[CAMPOS], salvo;
    identidade(&idx->original, valores);
    for (size_t i = 0; i < CAMPOS; i++) {
        if (!ler_numero(&f, &salvo) || salvo != valores[i]) return false;
    }
    idx->arvore = arvore_criar(estrutura, leitor_comparador(idx->leitor));
    if (!idx->arvore || !arvore_restaurar(idx->arvore, &f, idx->original.st_size))
        return false;
    uint64_t esperado = f.assinatura;
    return ler_numero(&f, &salvo) && salvo == esperado &&
           fgetc(arquivo) == EOF && !ferror(arquivo);
}

/* Também funciona quando a abertura parou no meio do cabeçalho. */
void indice_fechar(Indice *idx) {
    leitor_fechar(&idx->leitor);
    arvore_apagar(&idx->arvore);
    free(idx->coluna);
    idx->coluna = NULL;
}
