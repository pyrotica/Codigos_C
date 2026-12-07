
#ifndef TIPOS_H
#define TIPOS_H

#define TAM_NOME 50
#define TAM_ESP  40
#define ARQ_DADOS_PADRAO "upa_dados.txt"   
#define ARQ_BACKUP_BIN   "upa_backup.dat" 


struct Paciente {
    int  senha;              
    char nome[TAM_NOME];
    unsigned int prioridade : 1; 
    unsigned int ativo      : 1; 
};

struct Medico {
    int   id;
    char  nome[TAM_NOME];
    char  especialidade[TAM_ESP];
    struct Paciente *fila;       
    int   qtd_fila;
    int   cap_fila;
    int   proxima_senha;
};

struct Sistema {
    struct Medico *medicos;      
    int qtd;
    int cap;
};

#endif