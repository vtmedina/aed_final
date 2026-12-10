/*
 * Operação Temporal - Central de Despacho da Rede Elétrica
 * Interface: comandos de texto lidos da entrada padrão (teclado ou arquivo).
 *   ./central              -> modo interativo
 *   ./central < cenario.txt -> executa um arquivo de comandos
 *   ./central -q ...       -> começa em modo silencioso
 */
#include <ctype.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "central.h"

#define MAX_ARGS 16

static void ajuda(void)
{
    puts(
"Comandos (nomes com espaço devem ir entre aspas):\n"
" Instalações\n"
"  inst_add <uc> <tipo> \"<titular>\"   tipo: residencial|comercial|industrial|essencial\n"
"  inst_upd <uc> <tipo> \"<titular>\"\n"
"  inst_del <uc>\n"
"  inst_get <uc>\n"
"  inst_sem_energia [limite]\n"
"  inst_contar_sem_energia\n"
"  inst_tipo <tipo> [limite]\n"
" Equipes\n"
"  equipe_add \"<nome>\" <linha_viva|rede>\n"
"  equipe_list | equipe_disp | equipe_atend\n"
"  equipe_get \"<nome>\"\n"
"  equipe_da_inst <uc>\n"
" Chamados (fase de abertura)\n"
"  chamado_abrir <uc> <fio|poste|transformador|falta>\n"
"  chamado_cancelar <uc>\n"
"  chamado_proximo\n"
"  chamado_pend [limite]\n"
" Atendimento (fase de despacho)\n"
"  despachar            despacha o chamado mais urgente\n"
"  despachar_todos      repete até faltar chamado ou equipe\n"
"  encerrar \"<equipe>\"  a equipe avisou que terminou\n"
" Histórico\n"
"  hist_ver | hist_prox | hist_ant | hist_inicio\n"
"  cons_equipe \"<nome>\" | cons_inst <uc> | cons_cancelados | cons_tipo <tipo_chamado>\n"
" Outros\n"
"  resumo | silencio on|off | ajuda | sair");
}

/* Divide a linha em argumentos, respeitando aspas duplas. Altera a linha. */
static int tokenizar(char *s, char **argv, int max)
{
    int n = 0;
    while (*s && n < max) {
        while (isspace((unsigned char)*s)) s++;
        if (!*s) break;
        if (*s == '"') {
            argv[n++] = ++s;
            while (*s && *s != '"') s++;
        } else {
            argv[n++] = s;
            while (*s && !isspace((unsigned char)*s)) s++;
        }
        if (*s) *s++ = '\0';
    }
    return n;
}

static int parse_uc(const char *s, unsigned long long *out)
{
    char *fim;
    if (!*s || *s == '-') return -1;
    errno = 0;
    *out = strtoull(s, &fim, 10);
    return (*fim || errno) ? -1 : 0;
}

static int parse_limite(int argc, char **argv, int pos, size_t *lim)
{
    *lim = 20;                                   /* padrão: evita despejar milhões de linhas */
    if (argc <= pos) return 0;
    unsigned long long v;
    if (parse_uc(argv[pos], &v) != 0) return -1;
    *lim = (size_t)v;                            /* 0 = sem limite */
    return 0;
}

/* Junta argv[de..argc-1] com espaços (permite nomes sem aspas no fim do comando). */
static void juntar(char **argv, int de, int argc, char *buf, size_t tam)
{
    buf[0] = '\0';
    for (int i = de; i < argc; i++) {
        if (i > de) strncat(buf, " ", tam - strlen(buf) - 1);
        strncat(buf, argv[i], tam - strlen(buf) - 1);
    }
}

#define EXIGE(cond) do { if (!(cond)) { printf("Uso incorreto. Digite 'ajuda'.\n"); goto proximo; } } while (0)

int main(int argc_main, char **argv_main)
{
    Central c;
    if (central_init(&c) != 0) { fprintf(stderr, "Sem memória.\n"); return 1; }
    for (int i = 1; i < argc_main; i++)
        if (!strcmp(argv_main[i], "-q")) g_silencioso = 1;

    int tty = isatty(STDIN_FILENO);
    char linha[512], nome[TAM_NOME * 2];
    char *argv[MAX_ARGS];

    if (tty) { puts("Central de Despacho - Operação Temporal. Digite 'ajuda'."); }
    for (;;) {
        if (tty) { printf("> "); fflush(stdout); }
        if (!fgets(linha, sizeof linha, stdin)) break;
        if (!tty && linha[0] != '#' && linha[0] != '\n') {   /* eco ao executar arquivo */
            if (!g_silencioso) printf("> %s", linha);
        }
        int argc = tokenizar(linha, argv, MAX_ARGS);
        if (argc == 0 || argv[0][0] == '#') continue;
        const char *cmd = argv[0];
        unsigned long long uc;
        TipoInstalacao ti;
        TipoChamado tc;
        TipoEquipe te;
        size_t lim;

        if (!strcmp(cmd, "sair")) break;
        else if (!strcmp(cmd, "ajuda")) ajuda();
        else if (!strcmp(cmd, "silencio")) {
            EXIGE(argc == 2);
            g_silencioso = !strcmp(argv[1], "on");
        }
        else if (!strcmp(cmd, "inst_add") || !strcmp(cmd, "inst_upd")) {
            EXIGE(argc >= 4 && parse_uc(argv[1], &uc) == 0 && parse_tipo_inst(argv[2], &ti) == 0);
            juntar(argv, 3, argc, nome, sizeof nome);
            if (cmd[5] == 'a') {
                int r = reg_cadastrar(&c.inst, uc, nome, ti);
                if (r == 0) INFO("Instalação UC %llu cadastrada.\n", uc);
                else if (r == -1) printf("Erro: já existe instalação com a UC %llu.\n", uc);
                else printf("Erro: sem memória.\n");
            } else {
                if (reg_atualizar(&c.inst, uc, nome, ti) == 0) INFO("Instalação UC %llu atualizada.\n", uc);
                else printf("Erro: UC %llu não está cadastrada.\n", uc);
            }
        }
        else if (!strcmp(cmd, "inst_del")) {
            EXIGE(argc == 2 && parse_uc(argv[1], &uc) == 0);
            int r = reg_remover(&c.inst, uc);
            if (r == 0) INFO("Instalação UC %llu removida.\n", uc);
            else if (r == -1) printf("Erro: UC %llu não está cadastrada.\n", uc);
            else printf("Erro: a UC %llu possui chamado ativo e não pode ser removida.\n", uc);
        }
        else if (!strcmp(cmd, "inst_get")) {
            EXIGE(argc == 2 && parse_uc(argv[1], &uc) == 0);
            Instalacao *i = reg_buscar(&c.inst, uc);
            if (i) imprimir_instalacao(i); else printf("  UC %llu não encontrada.\n", uc);
        }
        else if (!strcmp(cmd, "inst_sem_energia")) {
            EXIGE(argc <= 2 && parse_limite(argc, argv, 1, &lim) == 0);
            reg_listar_sem_energia(&c.inst, lim);
        }
        else if (!strcmp(cmd, "inst_contar_sem_energia")) {
            printf("  Instalações sem energia: %zu\n", reg_contar_sem_energia(&c.inst));
        }
        else if (!strcmp(cmd, "inst_tipo")) {
            EXIGE(argc >= 2 && argc <= 3 && parse_tipo_inst(argv[1], &ti) == 0 && parse_limite(argc, argv, 2, &lim) == 0);
            reg_listar_tipo(&c.inst, ti, lim);
        }
        else if (!strcmp(cmd, "equipe_add")) {
            EXIGE(argc == 3 && parse_tipo_equipe(argv[2], &te) == 0);
            int r = eqr_cadastrar(&c.equipes, argv[1], te);
            if (r == 0) INFO("Equipe '%s' cadastrada (%s).\n", argv[1], str_tipo_equipe(te));
            else if (r == -1) printf("Erro: já existe equipe com o nome '%s'.\n", argv[1]);
            else if (r == -3) printf("Erro: nome vazio.\n");
            else printf("Erro: sem memória.\n");
        }
        else if (!strcmp(cmd, "equipe_list")) eqr_listar(&c.equipes);
        else if (!strcmp(cmd, "equipe_disp")) eqr_listar_disponiveis(&c.equipes);
        else if (!strcmp(cmd, "equipe_atend")) eqr_listar_em_atendimento(&c.equipes);
        else if (!strcmp(cmd, "equipe_get")) {
            EXIGE(argc >= 2);
            juntar(argv, 1, argc, nome, sizeof nome);
            Equipe *e = eqr_buscar(&c.equipes, nome);
            if (e) imprimir_equipe(e); else printf("  Equipe '%s' não encontrada.\n", nome);
        }
        else if (!strcmp(cmd, "equipe_da_inst")) {
            EXIGE(argc == 2 && parse_uc(argv[1], &uc) == 0);
            central_equipe_da_instalacao(&c, uc);
        }
        else if (!strcmp(cmd, "chamado_abrir")) {
            EXIGE(argc == 3 && parse_uc(argv[1], &uc) == 0 && parse_tipo_chamado(argv[2], &tc) == 0);
            central_abrir_chamado(&c, uc, tc);
        }
        else if (!strcmp(cmd, "chamado_cancelar")) {
            EXIGE(argc == 2 && parse_uc(argv[1], &uc) == 0);
            central_cancelar_chamado(&c, uc);
        }
        else if (!strcmp(cmd, "chamado_proximo")) central_proximo(&c);
        else if (!strcmp(cmd, "chamado_pend")) {
            EXIGE(argc <= 2 && parse_limite(argc, argv, 1, &lim) == 0);
            cc_listar(&c.chamados, lim);
        }
        else if (!strcmp(cmd, "despachar")) central_despachar(&c);
        else if (!strcmp(cmd, "despachar_todos")) {
            size_t k = 0;
            while (central_despachar(&c)) k++;
            printf("  %zu chamado(s) despachado(s).\n", k);
        }
        else if (!strcmp(cmd, "encerrar")) {
            EXIGE(argc >= 2);
            juntar(argv, 1, argc, nome, sizeof nome);
            central_encerrar(&c, nome);
        }
        else if (!strcmp(cmd, "hist_ver")) hist_mostrar_pagina(&c.hist);
        else if (!strcmp(cmd, "hist_prox")) { hist_proxima(&c.hist); hist_mostrar_pagina(&c.hist); }
        else if (!strcmp(cmd, "hist_ant")) { hist_anterior(&c.hist); hist_mostrar_pagina(&c.hist); }
        else if (!strcmp(cmd, "hist_inicio")) { hist_inicio(&c.hist); hist_mostrar_pagina(&c.hist); }
        else if (!strcmp(cmd, "cons_equipe")) {
            EXIGE(argc >= 2);
            juntar(argv, 1, argc, nome, sizeof nome);
            hist_por_equipe(&c.hist, nome);
        }
        else if (!strcmp(cmd, "cons_inst")) {
            EXIGE(argc == 2 && parse_uc(argv[1], &uc) == 0);
            hist_por_instalacao(&c.hist, uc);
        }
        else if (!strcmp(cmd, "cons_cancelados")) hist_cancelados(&c.hist);
        else if (!strcmp(cmd, "cons_tipo")) {
            EXIGE(argc == 2 && parse_tipo_chamado(argv[1], &tc) == 0);
            hist_por_tipo(&c.hist, tc);
        }
        else if (!strcmp(cmd, "resumo")) central_resumo(&c);
        else printf("Comando desconhecido: '%s'. Digite 'ajuda'.\n", cmd);
proximo:
        ;
    }

    central_destroy(&c);
    return 0;
}
