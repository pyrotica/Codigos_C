#ifndef FILA_H
#define FILA_H
#include "tipos.h"

int  fila_reservar(struct Medico *m, int minimo);              /* realloc se preciso */
int  fila_entrar(struct Medico *m, const struct Paciente *p);         /* retorna posicao (1..n) ou 0 */
int  fila_chamar(struct Medico *m, struct Paciente *saida);           /* remove o primeiro   */
void fila_listar(const struct Medico *m);

#endif
