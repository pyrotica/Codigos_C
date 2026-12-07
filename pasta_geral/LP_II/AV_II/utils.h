#ifndef UTILS_H
#define UTILS_H
#include <stddef.h>

void ler_linha(char *dest, size_t tam);
void ler_texto(const char *msg, char *dest, size_t tam);   /* nao aceita vazio */
int  ler_inteiro(const char *msg, int min, int max);       /* valida intervalo */
int  ler_sim_nao(const char *msg);                         /* 1 = sim, 0 = nao */
void limpar_tela(void);                                    /* limpa o terminal */
void pausar(void);                                         /* espera ENTER */

#endif
