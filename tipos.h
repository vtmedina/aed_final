#ifndef TIPOS_H
#define TIPOS_H

#include <stdio.h>
#include <stddef.h>

#define TAM_NOME 64

/* ---------- Enumerações ---------- */
typedef enum { INST_RESIDENCIAL, INST_COMERCIAL, INST_INDUSTRIAL, INST_ESSENCIAL } TipoInstalacao;
typedef enum { ENERGIA_COM, ENERGIA_SEM } StatusInstalacao;
typedef enum { EQ_LINHA_VIVA, EQ_REDE, EQ_NUM_TIPOS } TipoEquipe;
typedef enum { EQ_DISPONIVEL, EQ_EM_ATENDIMENTO } StatusEquipe;
typedef enum { CH_FIO_CAIDO, CH_POSTE, CH_TRANSFORMADOR, CH_FALTA_ENERGIA } TipoChamado;
typedef enum { CH_ABERTO, CH_EM_ATENDIMENTO, CH_CONCLUIDO, CH_CANCELADO } StatusChamado;

typedef struct Instalacao Instalacao;
typedef struct Chamado Chamado;
typedef struct Equipe Equipe;

/*
 * Cada entidade é alocada UMA vez (malloc) e carrega seus próprios campos de
 * encadeamento ("nós intrusivos"). As estruturas de dados só manipulam ponteiros:
 * mover uma entidade de uma estrutura para outra nunca copia nem realoca.
 */
struct Instalacao {
    unsigned long long uc;
    char titular[TAM_NOME];
    TipoInstalacao tipo;
    StatusInstalacao status;
    Chamado *ativo;               /* chamado aberto/em atendimento (ou NULL) */
    Instalacao *prox_hash;        /* encadeamento do balde da tabela hash */
    Instalacao *sem_ant;          /* lista duplamente encadeada "sem energia" */
    Instalacao *sem_prox;
};

struct Chamado {
    unsigned long id;             /* número de chegada (desempate FIFO) */
    unsigned long long uc;        /* só o número da UC, não ponteiro */
    TipoChamado tipo;
    int urgencia;                 /* 1, 2 ou 3 */
    char equipe[TAM_NOME];        /* só o nome; vazio até o despacho */
    StatusChamado status;
    long heap_idx;                /* posição no heap (-1 se fora dele) */
    Chamado *hist_ant;            /* lista duplamente encadeada do histórico */
    Chamado *hist_prox;
};

struct Equipe {
    char nome[TAM_NOME];
    TipoEquipe tipo;
    StatusEquipe status;
    Chamado *chamado;             /* NULL quando disponível */
    Equipe *prox_cadastro;        /* lista de cadastro */
    Equipe *prox_fila;            /* fila de disponíveis */
};

/* ---------- Utilidades de texto ---------- */
extern int g_silencioso;          /* 1 = suprime mensagens informativas */
#define INFO(...) do { if (!g_silencioso) printf(__VA_ARGS__); } while (0)

const char *str_tipo_inst(TipoInstalacao t);
const char *str_status_inst(StatusInstalacao s);
const char *str_tipo_equipe(TipoEquipe t);
const char *str_status_equipe(StatusEquipe s);
const char *str_tipo_chamado(TipoChamado t);
const char *str_status_chamado(StatusChamado s);

int parse_tipo_inst(const char *s, TipoInstalacao *t);
int parse_tipo_equipe(const char *s, TipoEquipe *t);
int parse_tipo_chamado(const char *s, TipoChamado *t);

TipoEquipe tipo_equipe_necessaria(TipoChamado t);   /* fio caído -> linha viva; demais -> rede */

void copiar_nome(char *dst, const char *src);

void imprimir_instalacao(const Instalacao *i);
void imprimir_chamado(const Chamado *c);
void imprimir_equipe(const Equipe *e);

#endif
