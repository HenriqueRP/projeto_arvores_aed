#include "formato.h"
#include <stdlib.h>
#include <string.h>

/* FNV-1a mistura cada byte com o resultado anterior, na ordem do arquivo. */
static void atualizar(Fluxo *f, unsigned char byte) {
    f->assinatura = (f->assinatura ^ byte) * UINT64_C(1099511628211);
}

/* Gravamos primeiro o byte menos significativo. Assim o arquivo não
 * depende da ordem dos bytes nem do tamanho das estruturas em memória. */
bool escrever_numero(Fluxo *f, uint64_t valor) {
    for (int i = 0; i < 8; i++) {
        unsigned char byte = (unsigned char)valor;
        if (fputc(byte, f->arquivo) == EOF) return false;
        atualizar(f, byte);
        valor >>= 8;
    }
    return true;
}

/* Um número incompleto indica truncamento, mesmo se faltou só um byte. */
bool ler_numero(Fluxo *f, uint64_t *valor) {
    *valor = 0;
    for (int i = 0; i < 8; i++) {
        int byte = fgetc(f->arquivo);
        if (byte == EOF) return false;
        atualizar(f, byte);
        *valor |= (uint64_t)byte << (8 * i);
    }
    return true;
}

/* O leitor rejeita bytes nulos no CSV. Podemos usar zero para marcar
 * o fim do texto, inclusive quando a chave é vazia. */
bool escrever_texto(Fluxo *f, const char *texto) {
    size_t n = strlen(texto) + 1;
    for (size_t i = 0; i < n; i++) atualizar(f, texto[i]);
    return fwrite(texto, 1, n, f->arquivo) == n;
}

/* O espaço cresce conforme os bytes realmente lidos. Quem recebe
 * a string fica responsável por liberá-la. */
char *ler_texto(Fluxo *f) {
    char *texto = NULL;
    size_t capacidade = 0;
    ssize_t n = getdelim(&texto, &capacidade, 0, f->arquivo);
    if (n <= 0 || texto[n - 1] != 0) {
        free(texto);
        return NULL;
    }
    for (ssize_t i = 0; i < n; i++) atualizar(f, texto[i]);
    return texto;
}

/* Cada nó começa com a marca de presença e sua altura ou cor. */
bool gravar_item(Fluxo *f, const ITEM *item, uint64_t metadado) {
    size_t n = item_quantidade_offsets(item);
    if (!escrever_numero(f, 1) || !escrever_numero(f, metadado) ||
        !escrever_texto(f, item_chave(item)) ||
        !escrever_numero(f, n)) return false;
    for (size_t i = 0; i < n; i++) {
        uint64_t pos;
        if (!item_offset(item, i, &pos) || !escrever_numero(f, pos))
            return false;
    }
    return true;
}

/* O CSV foi lido em ordem. Para a mesma chave, cada posição deve
 * avançar e continuar dentro do arquivo. */
ITEM *ler_item(Fluxo *f, uint64_t tamanho) {
    uint64_t n, anterior = 0;
    char *chave = ler_texto(f);
    ITEM *item = NULL;
    if (chave && ler_numero(f, &n) && n <= tamanho) {
        for (uint64_t i = 0; i < n; i++) {
            uint64_t pos;
            if (!ler_numero(f, &pos) || pos <= anterior || pos >= tamanho) {
                item_apagar(&item);
                break;
            }
            if (!i) item = item_criar(chave, pos);
            else if (!item_adicionar_offset(item, pos)) item_apagar(&item);
            if (!item) break;
            anterior = pos;
        }
    }
    free(chave);
    return item;
}

