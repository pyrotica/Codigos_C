/* fila.c - Operacoes sobre a fila de espera de UM medico */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fila.h"

/* Garante espaco para 'minimo' pacientes, dobrando a capacidade (realloc) */
int fila_reservar(struct Medico *m, int minimo)
{
    if (m == NULL) return 0;
    if (minimo <= m->cap_fila) return 1;

    int nova = (m->cap_fila > 0) ? m->cap_fila : 4;
    while (nova < minimo) nova *= 2;

    struct Paciente *tmp = realloc(m->fila, (size_t)nova * sizeof(struct Paciente));
    if (tmp == NULL) {
        fprintf(stderr, "Erro: falha ao realocar memoria da fila.\n");
        return 0;
    }
    m->fila = tmp;
    m->cap_fila = nova;
    return 1;
}

/* Preferenciais entram depois do ultimo preferencial; normais vao ao final */
int fila_entrar(struct Medico *m, const struct Paciente *p)
{
    if (m == NULL || p == NULL) return 0;
    if (!fila_reservar(m, m->qtd_fila + 1)) return 0;

    int pos = m->qtd_fila;
    if (p->prioridade) {
        pos = 0;
        while (pos < m->qtd_fila && m->fila[pos].prioridade) pos++;
    }
    /* abre espaco deslocando os pacientes seguintes */
    memmove(m->fila + pos + 1, m->fila + pos,
            (size_t)(m->qtd_fila - pos) * sizeof(struct Paciente));

    m->fila[pos] = *p;
    m->fila[pos].senha = m->proxima_senha++;
    m->fila[pos].ativo = 1;
    m->qtd_fila++;
    return pos + 1;
}

int fila_chamar(struct Medico *m, struct Paciente *saida)
{
    if (m == NULL || m->qtd_fila == 0) return 0;
    if (saida != NULL) *saida = m->fila[0];

    memmove(m->fila, m->fila + 1, (size_t)(m->qtd_fila - 1) * sizeof(struct Paciente));
    m->qtd_fila--;
    return 1;
}

void fila_listar(const struct Medico *m)
{
    if (m == NULL || m->qtd_fila == 0) {
        printf("   (fila vazia)\n");
        return;
    }
    /* aritmetica de ponteiros para percorrer o vetor */
    const struct Paciente *p;
    int pos = 1;
    for (p = m->fila; p < m->fila + m->qtd_fila; p++, pos++)
        printf("   %2d. Senha %03d - %s%s\n", pos, p->senha, p->nome,
               p->prioridade ? "  [PREFERENCIAL]" : "");
}