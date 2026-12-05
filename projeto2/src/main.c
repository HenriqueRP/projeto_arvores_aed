#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Nesta etapa o executável identifica a versão inicial. Rejeitamos
 * comandos ainda indisponíveis para evitar anunciar uma busca fictícia. */
int main(int argc, char **argv) {
    if (argc == 1 || (argc == 2 && strcmp(argv[1], "--help") == 0)) {
        puts("Projeto 2 - Etapa 2. Execute make test para verificar o ITEM e os leitores.");
        return EXIT_SUCCESS;
    }

    fputs("Os modos index e search ainda estão em desenvolvimento.\n", stderr);
    return EXIT_FAILURE;
}
