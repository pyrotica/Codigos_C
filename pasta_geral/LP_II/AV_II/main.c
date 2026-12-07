/* main.c - Menu principal do sistema de filas da UPA
   Uso: ./upa [arquivo_de_salvamento.txt]   (argc/argv escolhe o arquivo) */
//   Para testar o SVG: - - svgviewer.dev - -
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tipos.h"
#include "utils.h"
#include "medico.h"
#include "fila.h"
#include "arquivo.h"

static void menu(void)
{
    printf("\n========= UPA - CONTROLE DE FILAS =========\n"
           " 1. Cadastrar paciente (seu nome)\n"
           " 2. Ver filas dos medicos\n"
           " 3. Entrar em uma fila\n"
           " 4. Chamar proximo paciente (recepcao)\n"
           " 5. Cadastrar medico\n"
           " 6. Gerar relatorio (TXT ou SVG)\n"
           " 7. Apagar arquivo de salvamento\n"
           " 8. Fazer backup binario\n"
           " 9. Restaurar backup binario\n"
           " 0. Salvar e sair\n");
}

/* ---------- inicio: usar save existente ou reescrever ---------- */

static void criar_exemplo(struct Sistema *s)
{
    sistema_adicionar_medico(s, "Ana Souza", "Clinico Geral");
    sistema_adicionar_medico(s, "Carlos Lima", "Pediatria");
    sistema_adicionar_medico(s, "Marta Reis", "Ortopedia");
}

/* Retorna 1 se o sistema ficou pronto para uso, 0 em caso de erro grave */
static int iniciar_dados(struct Sistema *s, char *arq, size_t tam)
{
    for (;;) {
        if (!arquivo_existe(arq)) {
            printf("Arquivo '%s' nao encontrado.\n"
                   "Um novo sera criado com dados de exemplo.\n", arq);
            criar_exemplo(s);
            return salvar_txt(s, arq);
        }

        printf("Encontrei o arquivo de salvamento '%s'.\n"
               " 1. Usar o arquivo existente (continuar de onde parou)\n"
               " 2. Reescrever (apaga o conteudo e comeca do zero)\n"
               " 3. Informar outro nome de arquivo .txt\n", arq);
        int op = ler_inteiro("Opcao: ", 1, 3);

        if (op == 1) {
            struct Sistema novo;
            if (!sistema_iniciar(&novo)) return 0;
            if (carregar_txt(&novo, arq) == 1) {
                sistema_liberar(s);
                *s = novo;               /* copia a struct (e seus ponteiros) */
                printf("Dados carregados de '%s'.\n", arq);
                return 1;
            }
            sistema_liberar(&novo);
            printf("[!] O arquivo esta com formato invalido. Escolha outra opcao.\n\n");
        } else if (op == 2) {
            if (ler_sim_nao("Todo o conteudo atual sera perdido. Confirmar")) {
                sistema_liberar(s);
                if (!sistema_iniciar(s)) return 0;
                criar_exemplo(s);
                printf("Arquivo reescrito com dados de exemplo.\n");
                return salvar_txt(s, arq);
            }
            printf("\n");
        } else {
            ler_texto("Nome do arquivo (ex: meus_dados.txt): ", arq, tam);
            printf("\n");
        }
    }
}

/* ---------- acoes do menu ---------- */

static void cadastrar_paciente(struct Paciente *p, int *tem)
{
    memset(p, 0, sizeof(struct Paciente));
    ler_texto("Nome do paciente: ", p->nome, TAM_NOME);
    p->prioridade = ler_sim_nao("Atendimento preferencial (idoso/gestante/PCD)") ? 1 : 0;
    *tem = 1;
    printf("Paciente '%s' cadastrado.\n", p->nome);
}

static void entrar_na_fila(struct Sistema *s, struct Paciente *p, int *tem, const char *arq)
{
    if (!*tem) { printf("Cadastre o paciente primeiro (opcao 1).\n"); return; }
    if (s->qtd == 0) { printf("Nao ha medicos cadastrados.\n"); return; }

    struct Medico *sug = sistema_menor_fila(s);
    printf("\n--- Medicos disponiveis ---\n");
    for (const struct Medico *m = s->medicos; m < s->medicos + s->qtd; m++)
        printf("[%d] %s - %s (fila: %d)\n", m->id, m->nome,
               m->especialidade, m->qtd_fila);
    if (sug != NULL)
        printf("Sugestao: [%d] %s tem a menor fila.\n", sug->id, sug->nome);

    int id = ler_inteiro("ID do medico: ", 1, 100000);
    struct Medico *m = sistema_buscar(s, id);
    if (m == NULL) { printf("Medico nao encontrado.\n"); return; }

    int pos = fila_entrar(m, p);
    if (pos == 0) { printf("Nao foi possivel entrar na fila.\n"); return; }

    printf("Voce entrou na fila de Dr(a). %s (%s). Senha %03d, posicao %d.\n",
           m->nome, m->especialidade, m->fila[pos - 1].senha, pos);
    *tem = 0;                       /* paciente ja esta na fila */
    salvar_txt(s, arq);
}

static void chamar_proximo(struct Sistema *s, const char *arq)
{
    sistema_listar(s);
    if (s->qtd == 0) return;
    struct Medico *m = sistema_buscar(s, ler_inteiro("ID do medico: ", 1, 100000));
    struct Paciente chamado;
    if (m == NULL)
        printf("Medico nao encontrado.\n");
    else if (!fila_chamar(m, &chamado))
        printf("A fila deste medico esta vazia.\n");
    else {
        printf(">>> Chamando senha %03d: %s -> Dr(a). %s\n",
               chamado.senha, chamado.nome, m->nome);
        salvar_txt(s, arq);
    }
}

static void cadastrar_medico(struct Sistema *s, const char *arq)
{
    char nome[TAM_NOME], esp[TAM_ESP];
    ler_texto("Nome do medico: ", nome, sizeof nome);
    ler_texto("Especialidade: ", esp, sizeof esp);
    if (sistema_adicionar_medico(s, nome, esp) != NULL) {
        printf("Medico cadastrado.\n");
        salvar_txt(s, arq);
    }
}

static void gerar_relatorio(const struct Sistema *s)
{
    printf("1. TXT   2. SVG\n");
    int op = ler_inteiro("Formato: ", 1, 2);

    /* ponteiro para funcao escolhe o exportador */
    Exportador exportar = (op == 1) ? exportar_txt : exportar_svg;
    const char *nome = (op == 1) ? "relatorio_filas.txt" : "relatorio_filas.svg";

    if (exportar(s, nome)) {
        printf("Arquivo '%s' gerado com sucesso.\n", nome);
        if (ler_sim_nao("Exibir o conteudo aqui no terminal (para copiar)"))
            exibir_arquivo(nome);
    }
}

static void restaurar_backup(struct Sistema *s, const char *arq)
{
    if (!arquivo_existe(ARQ_BACKUP_BIN)) {
        printf("Nenhum backup encontrado ('%s').\n", ARQ_BACKUP_BIN);
        return;
    }
    if (!ler_sim_nao("Isso substitui os dados atuais. Continuar")) return;

    struct Sistema novo;
    if (!sistema_iniciar(&novo)) return;
    if (carregar_bin(&novo, ARQ_BACKUP_BIN) == 1) {
        sistema_liberar(s);
        *s = novo;
        salvar_txt(s, arq);
        printf("Backup restaurado.\n");
    } else {
        sistema_liberar(&novo);
        printf("Backup invalido. Dados atuais mantidos.\n");
    }
}

int main(int argc, char *argv[])
{
    char arquivo[128];
    snprintf(arquivo, sizeof arquivo, "%s", (argc > 1) ? argv[1] : ARQ_DADOS_PADRAO);

    struct Sistema sistema;
    struct Paciente atual;
    int tem_paciente = 0, opcao;

    if (!sistema_iniciar(&sistema)) return EXIT_FAILURE;
    if (!iniciar_dados(&sistema, arquivo, sizeof arquivo)) {
        fprintf(stderr, "Nao foi possivel iniciar o sistema.\n");
        sistema_liberar(&sistema);
        return EXIT_FAILURE;
    }
    pausar();

    do {
        limpar_tela();
        menu();
        opcao = ler_inteiro("Opcao: ", 0, 9);
        limpar_tela();
        switch (opcao) {
            case 1: cadastrar_paciente(&atual, &tem_paciente);                break;
            case 2: sistema_listar(&sistema);                                 break;
            case 3: entrar_na_fila(&sistema, &atual, &tem_paciente, arquivo); break;
            case 4: chamar_proximo(&sistema, arquivo);                        break;
            case 5: cadastrar_medico(&sistema, arquivo);                      break;
            case 6: gerar_relatorio(&sistema);                                break;
            case 7:
                if (ler_sim_nao("Apagar o arquivo de salvamento?"))
                    printf(apagar_arquivo(arquivo)
                           ? "Arquivo apagado (sera recriado no proximo salvamento).\n"
                           : "Arquivo nao existe.\n");
                break;
            case 8:
                if (salvar_bin(&sistema, ARQ_BACKUP_BIN))
                    printf("Backup salvo em '%s'.\n", ARQ_BACKUP_BIN);
                break;
            case 9: restaurar_backup(&sistema, arquivo);                      break;
            case 0:
                if (salvar_txt(&sistema, arquivo))
                    printf("Dados salvos em '%s'. Ate logo!\n", arquivo);
                break;
        }
        if (opcao != 0)
            pausar();
    } while (opcao != 0);

    sistema_liberar(&sistema);
    return 0;
}