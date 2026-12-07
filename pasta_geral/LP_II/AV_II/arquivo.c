/* arquivo.c - Salvamento (TXT), backup (binario) e relatorios (TXT e SVG) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
#include "arquivo.h"
#include "medico.h"
#include "fila.h"

#define CABECALHO_SAVE "UPA_FILAS_V1"

int arquivo_existe(const char *caminho)
{
    FILE *f = fopen(caminho, "r");
    if (f == NULL) return 0;
    fclose(f);
    return 1;
}

int apagar_arquivo(const char *caminho)
{
    return remove(caminho) == 0;
}

/* Mostra o arquivo no terminal (util em IDEs online, onde nao da para abrir o SVG) */
int exibir_arquivo(const char *caminho)
{
    FILE *f = fopen(caminho, "r");
    if (f == NULL) return 0;
    int ch;
    while ((ch = fgetc(f)) != EOF)
        putchar(ch);
    fclose(f);
    return 1;
}

/* ================= SALVAMENTO EM TEXTO ================= */

/* escreve o texto trocando ';' (separador do formato) por ',' */
static void escrever_campo(FILE *f, const char *txt)
{
    for (const char *p = txt; *p != '\0'; p++)
        fputc(*p == ';' ? ',' : *p, f);
}

/* Formato:
   UPA_FILAS_V1
   MEDICO;id;proxima_senha;nome;especialidade
   PACIENTE;senha;prioridade;nome        (pertence ao MEDICO acima) */
int salvar_txt(const struct Sistema *s, const char *caminho)
{
    FILE *f = fopen(caminho, "w");
    if (f == NULL) {
        perror("Erro ao salvar arquivo de dados");
        return 0;
    }
    fprintf(f, "%s\n", CABECALHO_SAVE);
    for (const struct Medico *m = s->medicos; m < s->medicos + s->qtd; m++) {
        fprintf(f, "MEDICO;%d;%d;", m->id, m->proxima_senha);
        escrever_campo(f, m->nome);
        fputc(';', f);
        escrever_campo(f, m->especialidade);
        fputc('\n', f);

        for (const struct Paciente *p = m->fila; p < m->fila + m->qtd_fila; p++) {
            fprintf(f, "PACIENTE;%d;%d;", p->senha, (int)p->prioridade);
            escrever_campo(f, p->nome);
            fputc('\n', f);
        }
    }
    fclose(f);
    return 1;
}

int carregar_txt(struct Sistema *s, const char *caminho)
{
    FILE *f = fopen(caminho, "r");
    if (f == NULL) return 0;

    char linha[256];
    struct Medico *atual = NULL;
    int ok = 1;

    if (fgets(linha, sizeof linha, f) == NULL ||
        strncmp(linha, CABECALHO_SAVE, strlen(CABECALHO_SAVE)) != 0)
        ok = 0;

    while (ok && fgets(linha, sizeof linha, f) != NULL) {
        linha[strcspn(linha, "\r\n")] = '\0';
        if (linha[0] == '\0' || linha[0] == '#') continue;

        if (strncmp(linha, "MEDICO;", 7) == 0) {
            int id, prox;
            char nome[TAM_NOME], esp[TAM_ESP];
            if (sscanf(linha + 7, "%d;%d;%49[^;];%39[^\n]", &id, &prox, nome, esp) != 4
                || id <= 0 || prox < 1) { ok = 0; break; }
            atual = sistema_adicionar_medico(s, nome, esp);
            if (atual == NULL) { ok = 0; break; }
            atual->id = id;
            atual->proxima_senha = prox;

        } else if (strncmp(linha, "PACIENTE;", 9) == 0) {
            int senha, prio;
            char nome[TAM_NOME];
            if (atual == NULL ||
                sscanf(linha + 9, "%d;%d;%49[^\n]", &senha, &prio, nome) != 3 ||
                senha <= 0 || !fila_reservar(atual, atual->qtd_fila + 1))
                { ok = 0; break; }

            struct Paciente *p = atual->fila + atual->qtd_fila;
            memset(p, 0, sizeof(struct Paciente));
            p->senha = senha;
            strncpy(p->nome, nome, TAM_NOME - 1);
            p->prioridade = prio ? 1 : 0;
            p->ativo = 1;
            atual->qtd_fila++;
        } else {
            ok = 0;                      /* linha desconhecida */
        }
    }
    fclose(f);
    return ok ? 1 : -1;
}

/* ================= BACKUP BINARIO ================= */

int salvar_bin(const struct Sistema *s, const char *caminho)
{
    FILE *f = fopen(caminho, "wb");
    if (f == NULL) {
        perror("Erro ao criar backup binario");
        return 0;
    }
    fwrite(&s->qtd, sizeof(int), 1, f);
    for (const struct Medico *m = s->medicos; m < s->medicos + s->qtd; m++) {
        fwrite(m, sizeof(struct Medico), 1, f);                           /* cabecalho */
        fwrite(m->fila, sizeof(struct Paciente), (size_t)m->qtd_fila, f); /* bloco     */
    }
    fclose(f);
    return 1;
}

int carregar_bin(struct Sistema *s, const char *caminho)
{
    FILE *f = fopen(caminho, "rb");
    if (f == NULL) return 0;

    /* tamanho do arquivo com fseek/ftell; volta ao inicio com rewind */
    fseek(f, 0, SEEK_END);
    long tamanho = ftell(f);
    rewind(f);
    if (tamanho < (long)sizeof(int)) { fclose(f); return -1; }

    int qtd = 0;
    if (fread(&qtd, sizeof(int), 1, f) != 1 || qtd < 0) { fclose(f); return -1; }

    for (int i = 0; i < qtd; i++) {
        struct Medico tmp;
        if (fread(&tmp, sizeof(struct Medico), 1, f) != 1 || tmp.qtd_fila < 0)
            { fclose(f); return -1; }

        struct Medico *m = sistema_adicionar_medico(s, tmp.nome, tmp.especialidade);
        if (m == NULL || !fila_reservar(m, tmp.qtd_fila)) { fclose(f); return -1; }

        m->id = tmp.id;
        m->proxima_senha = tmp.proxima_senha;
        if (fread(m->fila, sizeof(struct Paciente), (size_t)tmp.qtd_fila, f)
            != (size_t)tmp.qtd_fila) { fclose(f); return -1; }
        m->qtd_fila = tmp.qtd_fila;
    }
    fclose(f);
    return 1;
}

/* ================= RELATORIO TXT ================= */

int exportar_txt(const struct Sistema *s, const char *caminho)
{
    FILE *f = fopen(caminho, "w");
    if (f == NULL) {
        perror("Erro ao criar TXT");
        return 0;
    }
    fprintf(f, "RELATORIO DE FILAS - UPA\n");
    fprintf(f, "%-4s %-25s %-22s %s\n", "ID", "MEDICO", "ESPECIALIDADE", "FILA");
    fprintf(f, "-----------------------------------------------------------\n");

    int total = 0;
    for (const struct Medico *m = s->medicos; m < s->medicos + s->qtd; m++) {
        fprintf(f, "%-4d %-25s %-22s %d\n",
                m->id, m->nome, m->especialidade, m->qtd_fila);
        total += m->qtd_fila;
    }
    fprintf(f, "-----------------------------------------------------------\n");
    fprintf(f, "Total de pacientes aguardando: %d\n", total);
    fclose(f);
    return 1;
}

/* ================= RELATORIO SVG ================= */

static void escrever_xml(FILE *f, const char *txt)
{
    for (const char *p = txt; *p != '\0'; p++) {
        switch (*p) {
             case '&': fputs("&" "amp;", f);  break;
            case '<': fputs("&" "lt;", f);   break;
            case '>': fputs("&" "gt;", f);   break;
            case '"': fputs("&" "quot;", f); break;
            default:  fputc(*p, f);
        }
    }
}

/* Define cor, cor de fundo e rotulo conforme o tamanho da fila.
   Usa ponteiros para ponteiros para devolver tres resultados. */
static void classificar(int qtd, const char **cor, const char **fundo,
                        const char **rotulo)
{
    if (qtd <= 5)       { *cor = "#2e9e5b"; *fundo = "#e3f5ea"; *rotulo = "Livre"; }
    else if (qtd <= 10) { *cor = "#c48a00"; *fundo = "#fff3cd"; *rotulo = "Moderada"; }
    else                { *cor = "#d9363e"; *fundo = "#fde4e5"; *rotulo = "Cheia"; }
}

int exportar_svg(const struct Sistema *s, const char *caminho)
{
    FILE *f = fopen(caminho, "w");
    if (f == NULL) {
        perror("Erro ao criar SVG");
        return 0;
    }

    const int largura = 900, topo = 120, card_h = 80, gap = 14;
    const int trilho_x = 370, trilho_w = 280;
    int altura = topo + s->qtd * (card_h + gap) + 70;

    int total = 0, escala = 10;               /* escala minima de 10 pacientes */
    for (const struct Medico *m = s->medicos; m < s->medicos + s->qtd; m++) {
        total += m->qtd_fila;
        if (m->qtd_fila > escala) escala = m->qtd_fila;
    }

    char data[32];
    time_t agora = time(NULL);
    strftime(data, sizeof data, "%d/%m/%Y %H:%M", localtime(&agora));

    fprintf(f, "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\"%d\" height=\"%d\" "
               "viewBox=\"0 0 %d %d\" font-family=\"Segoe UI, Arial, sans-serif\">\n",
            largura, altura, largura, altura);
    fprintf(f, "<rect width=\"%d\" height=\"%d\" fill=\"#f1f4f8\"/>\n", largura, altura);

    /* cabecalho */
    fprintf(f, "<rect width=\"%d\" height=\"92\" fill=\"#0b5ea8\"/>\n", largura);
    fprintf(f, "<text x=\"30\" y=\"46\" font-size=\"28\" font-weight=\"bold\" "
               "fill=\"#ffffff\">Filas de espera - UPA</text>\n");
    fprintf(f, "<text x=\"30\" y=\"72\" font-size=\"14\" fill=\"#cfe3f7\">"
               "Atualizado em %s  |  %d medico(s)  |  %d paciente(s) aguardando"
               "</text>\n", data, s->qtd, total);

    /* um cartao por medico */
    int i = 0;
    for (const struct Medico *m = s->medicos; m < s->medicos + s->qtd; m++, i++) {
        const char *cor, *fundo, *rotulo;
        classificar(m->qtd_fila, &cor, &fundo, &rotulo);

        int y = topo + i * (card_h + gap);
        int preench = m->qtd_fila * trilho_w / escala;
        if (preench > trilho_w) preench = trilho_w;
        char inicial = isalpha((unsigned char)m->nome[0])
                       ? (char)toupper((unsigned char)m->nome[0]) : '?';

        fprintf(f, "<rect x=\"30\" y=\"%d\" width=\"840\" height=\"%d\" rx=\"12\" "
                   "fill=\"#ffffff\" stroke=\"#dbe2ea\"/>\n", y, card_h);
        fprintf(f, "<rect x=\"30\" y=\"%d\" width=\"8\" height=\"%d\" rx=\"4\" "
                   "fill=\"%s\"/>\n", y, card_h, cor);

        /* avatar com a inicial do medico */
        fprintf(f, "<circle cx=\"80\" cy=\"%d\" r=\"24\" fill=\"%s\"/>\n",
                y + card_h / 2, fundo);
        fprintf(f, "<text x=\"80\" y=\"%d\" font-size=\"22\" font-weight=\"bold\" "
                   "text-anchor=\"middle\" fill=\"%s\">%c</text>\n",
                y + card_h / 2 + 8, cor, inicial);

        /* nome e especialidade */
        fprintf(f, "<text x=\"120\" y=\"%d\" font-size=\"18\" font-weight=\"bold\" "
                   "fill=\"#1d2733\">", y + 35);
        escrever_xml(f, m->nome);
        fprintf(f, "</text>\n<text x=\"120\" y=\"%d\" font-size=\"13\" "
                   "fill=\"#6b7785\">", y + 58);
        escrever_xml(f, m->especialidade);
        fprintf(f, "</text>\n");

        /* barra de progresso */
        fprintf(f, "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"18\" rx=\"9\" "
                   "fill=\"#e6ebf1\"/>\n", trilho_x, y + 31, trilho_w);
        if (preench > 0)
            fprintf(f, "<rect x=\"%d\" y=\"%d\" width=\"%d\" height=\"18\" rx=\"9\" "
                       "fill=\"%s\"/>\n", trilho_x, y + 31,
                    preench < 18 ? 18 : preench, cor);

        /* numero e etiqueta de status */
        fprintf(f, "<text x=\"725\" y=\"%d\" font-size=\"28\" font-weight=\"bold\" "
                   "text-anchor=\"end\" fill=\"#1d2733\">%d</text>\n",
                y + 50, m->qtd_fila);
        fprintf(f, "<rect x=\"745\" y=\"%d\" width=\"100\" height=\"26\" rx=\"13\" "
                   "fill=\"%s\"/>\n", y + 27, fundo);
        fprintf(f, "<text x=\"795\" y=\"%d\" font-size=\"13\" font-weight=\"bold\" "
                   "text-anchor=\"middle\" fill=\"%s\">%s</text>\n",
                y + 45, cor, rotulo);
    }

    /* legenda */
    int ly = topo + s->qtd * (card_h + gap) + 25;
    fprintf(f, "<circle cx=\"45\" cy=\"%d\" r=\"6\" fill=\"#2e9e5b\"/>"
               "<text x=\"58\" y=\"%d\" font-size=\"13\" fill=\"#4a5663\">Livre (0 a 5)</text>\n",
            ly, ly + 4);
    fprintf(f, "<circle cx=\"190\" cy=\"%d\" r=\"6\" fill=\"#c48a00\"/>"
               "<text x=\"203\" y=\"%d\" font-size=\"13\" fill=\"#4a5663\">Moderada (6 a 10)</text>\n",
            ly, ly + 4);
    fprintf(f, "<circle cx=\"355\" cy=\"%d\" r=\"6\" fill=\"#d9363e\"/>"
               "<text x=\"368\" y=\"%d\" font-size=\"13\" fill=\"#4a5663\">Cheia (11 ou mais)</text>\n",
            ly, ly + 4);

    fprintf(f, "</svg>\n");
    fclose(f);
    return 1;
}
