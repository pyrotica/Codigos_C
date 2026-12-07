/* medico.c - Gerencia o vetor dinamico de medicos */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "medico.h"
#include "fila.h"

int sistema_iniciar(struct Sistema *s)
{
    if (s == NULL) return 0;
    s->qtd = 0;
    s->cap = 2;
    s->medicos = calloc((size_t)s->cap, sizeof(struct Medico));
    if (s->medicos == NULL) {
        fprintf(stderr, "Erro: sem memoria para iniciar o sistema.\n");
        s->cap = 0;
        return 0;
    }
    return 1;
}

void sistema_liberar(struct Sistema *s)
{
    if (s == NULL || s->medicos == NULL) return;
    for (int i = 0; i < s->qtd; i++)
        free(s->medicos[i].fila);        /* libera cada fila */
    free(s->medicos);                    /* e depois o vetor de medicos */
    s->medicos = NULL;
    s->qtd = s->cap = 0;
}

struct Medico *sistema_adicionar_medico(struct Sistema *s, const char *nome, const char *esp)
{
    if (s == NULL) return NULL;

    if (s->qtd == s->cap) {
        int nova = s->cap * 2;
        struct Medico *tmp = realloc(s->medicos, (size_t)nova * sizeof(struct Medico));
        if (tmp == NULL) {
            fprintf(stderr, "Erro: falha ao realocar lista de medicos.\n");
            return NULL;
        }
        s->medicos = tmp;
        s->cap = nova;
    }

    struct Medico *m = s->medicos + s->qtd;     /* aritmetica de ponteiros */
    memset(m, 0, sizeof(struct Medico));
    m->id = s->qtd + 1;
    strncpy(m->nome, nome, TAM_NOME - 1);
    strncpy(m->especialidade, esp, TAM_ESP - 1);
    m->proxima_senha = 1;

    m->fila = calloc(4, sizeof(struct Paciente));
    if (m->fila == NULL) {
        fprintf(stderr, "Erro: sem memoria para a fila do medico.\n");
        return NULL;
    }
    m->cap_fila = 4;
    s->qtd++;
    return m;
}

struct Medico *sistema_buscar(const struct Sistema *s, int id)
{
    if (s == NULL) return NULL;
    for (struct Medico *p = s->medicos; p < s->medicos + s->qtd; p++)
        if (p->id == id) return p;
    return NULL;                         /* ponteiro nulo = nao encontrado */
}

struct Medico *sistema_menor_fila(const struct Sistema *s)
{
    if (s == NULL || s->qtd == 0) return NULL;
    struct Medico *menor = s->medicos;
    for (struct Medico *p = s->medicos + 1; p < s->medicos + s->qtd; p++)
        if (p->qtd_fila < menor->qtd_fila) menor = p;
    return menor;
}

/* comparador usado pelo qsort (ponteiro para funcao) */
static int cmp_fila(const void *a, const void *b)
{
    const struct Medico *x = *(struct Medico *const *)a;
    const struct Medico *y = *(struct Medico *const *)b;
    return x->qtd_fila - y->qtd_fila;
}

/* Devolve vetor de ponteiros (Medico **) ordenado da menor para a maior fila.
   Quem chama deve usar free() no resultado. */
struct Medico **sistema_ranking(const struct Sistema *s)
{
    if (s == NULL || s->qtd == 0) return NULL;
    struct Medico **v = malloc((size_t)s->qtd * sizeof(struct Medico *));
    if (v == NULL) return NULL;
    for (int i = 0; i < s->qtd; i++)
        v[i] = &s->medicos[i];
    qsort(v, (size_t)s->qtd, sizeof(struct Medico *), cmp_fila);
    return v;
}

void sistema_listar(const struct Sistema *s)
{
    if (s == NULL || s->qtd == 0) {
        printf("Nenhum medico cadastrado.\n");
        return;
    }
    struct Medico **rank = sistema_ranking(s);
    if (rank == NULL) {
        printf("Erro ao montar a lista.\n");
        return;
    }
    printf("\n=== MEDICOS (menor fila primeiro) ===\n");
    for (int i = 0; i < s->qtd; i++) {
        struct Medico *m = *(rank + i);         /* ponteiro de ponteiro */
        printf("[%d] Dr(a). %s - %s | Fila: %d paciente(s)\n",
               m->id, m->nome, m->especialidade, m->qtd_fila);
        fila_listar(m);
    }
    free(rank);
}