#ifndef ARQUIVO_H
#define ARQUIVO_H
#include "tipos.h"

/* Tipo ponteiro para funcao: permite escolher TXT ou SVG em tempo de execucao */
typedef int (*Exportador)(const struct Sistema *s, const char *caminho);

int arquivo_existe(const char *caminho);

/* Salvamento em TEXTO (usado como "save" do programa) */
int salvar_txt(const struct Sistema *s, const char *caminho);
int carregar_txt(struct Sistema *s, const char *caminho);   /* 1 ok, 0 nao existe, -1 formato invalido */

/* Backup em BINARIO (fwrite/fread) */
int salvar_bin(const struct Sistema *s, const char *caminho);
int carregar_bin(struct Sistema *s, const char *caminho);   /* 1 ok, 0 nao existe, -1 erro */

/* Relatorios */
int exportar_txt(const struct Sistema *s, const char *caminho);
int exportar_svg(const struct Sistema *s, const char *caminho);

int apagar_arquivo(const char *caminho);
int exibir_arquivo(const char *caminho);   /* imprime o conteudo no terminal */

#endif