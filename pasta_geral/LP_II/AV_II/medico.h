#ifndef MEDICO_H
#define MEDICO_H
#include "tipos.h"

int      sistema_iniciar(struct Sistema *s);
void     sistema_liberar(struct Sistema *s);
struct Medico  *sistema_adicionar_medico(struct Sistema *s, const char *nome, const char *esp);
struct Medico  *sistema_buscar(const struct Sistema *s, int id);
struct Medico  *sistema_menor_fila(const struct Sistema *s);
struct Medico **sistema_ranking(const struct Sistema *s);   /* ponteiro de ponteiro, ordenado */
void     sistema_listar(const struct Sistema *s);

#endif