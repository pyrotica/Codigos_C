/* utils.c - Leitura e validacao de entradas do usuario */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "utils.h"

/* Comando de limpar tela depende do sistema operacional */
#ifdef _WIN32
#define CMD_LIMPAR "cls"
#else
#define CMD_LIMPAR "clear"
#endif

void ler_linha(char *dest, size_t tam)
{
    if (fgets(dest, (int)tam, stdin) == NULL) {
        /* fim da entrada (Ctrl+D / Ctrl+Z): encerra para nao entrar em laco infinito */
        fprintf(stderr, "\nEntrada encerrada. Saindo do programa.\n");
        exit(EXIT_FAILURE);
    }
    char *nl = strchr(dest, '\n');
    if (nl != NULL)
        *nl = '\0';
    else {                       /* linha maior que o buffer: descarta o resto */
        int c;
        while ((c = getchar()) != '\n' && c != EOF);
    }
}

void ler_texto(const char *msg, char *dest, size_t tam)
{
    do {
        printf("%s", msg);
        ler_linha(dest, tam);
        if (dest[0] == '\0')
            printf("  [!] O campo nao pode ficar vazio.\n");
    } while (dest[0] == '\0');
}

int ler_inteiro(const char *msg, int min, int max)
{
    char buf[32], *fim;
    long v;
    for (;;) {
        printf("%s", msg);
        ler_linha(buf, sizeof buf);
        v = strtol(buf, &fim, 10);
        if (buf[0] != '\0' && *fim == '\0' && v >= min && v <= max)
            return (int)v;
        printf("  [!] Digite um numero entre %d e %d.\n", min, max);
    }
}

int ler_sim_nao(const char *msg)
{
    char buf[8];
    for (;;) {
        printf("%s (s/n): ", msg);
        ler_linha(buf, sizeof buf);
        char c = (char)tolower((unsigned char)buf[0]);
        if (c == 's') return 1;
        if (c == 'n') return 0;
        printf("  [!] Responda com 's' ou 'n'.\n");
    }
}

void limpar_tela(void)
{
    if (system(CMD_LIMPAR) != 0)
        printf("\n\n\n");          /* alternativa caso o comando falhe */
}

void pausar(void)
{
    char buf[8];
    printf("\nPressione ENTER para continuar...");
    ler_linha(buf, sizeof buf);
}
