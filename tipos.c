#include "tipos.h"
#include <string.h>
#include <strings.h>

int g_silencioso = 0;

static const char *const N_INST[] = {"Residencial", "Comercial", "Industrial", "Serviço essencial"};
static const char *const N_ST_INST[] = {"Com energia", "Sem energia"};
static const char *const N_EQ[] = {"Linha viva", "Rede"};
static const char *const N_ST_EQ[] = {"Disponível", "Em atendimento"};
static const char *const N_CH[] = {"Fio caído", "Poste danificado", "Transformador com defeito", "Falta de energia"};
static const char *const N_ST_CH[] = {"Aberto", "Em atendimento", "Concluído", "Cancelado"};

const char *str_tipo_inst(TipoInstalacao t) { return N_INST[t]; }
const char *str_status_inst(StatusInstalacao s) { return N_ST_INST[s]; }
const char *str_tipo_equipe(TipoEquipe t) { return N_EQ[t]; }
const char *str_status_equipe(StatusEquipe s) { return N_ST_EQ[s]; }
const char *str_tipo_chamado(TipoChamado t) { return N_CH[t]; }
const char *str_status_chamado(StatusChamado s) { return N_ST_CH[s]; }

int parse_tipo_inst(const char *s, TipoInstalacao *t)
{
    if (!strcasecmp(s, "residencial")) { *t = INST_RESIDENCIAL; return 0; }
    if (!strcasecmp(s, "comercial")) { *t = INST_COMERCIAL; return 0; }
    if (!strcasecmp(s, "industrial")) { *t = INST_INDUSTRIAL; return 0; }
    if (!strcasecmp(s, "essencial") || !strcasecmp(s, "servico_essencial")) { *t = INST_ESSENCIAL; return 0; }
    return -1;
}

int parse_tipo_equipe(const char *s, TipoEquipe *t)
{
    if (!strcasecmp(s, "linha_viva")) { *t = EQ_LINHA_VIVA; return 0; }
    if (!strcasecmp(s, "rede")) { *t = EQ_REDE; return 0; }
    return -1;
}

int parse_tipo_chamado(const char *s, TipoChamado *t)
{
    if (!strcasecmp(s, "fio") || !strcasecmp(s, "fio_caido")) { *t = CH_FIO_CAIDO; return 0; }
    if (!strcasecmp(s, "poste")) { *t = CH_POSTE; return 0; }
    if (!strcasecmp(s, "transformador")) { *t = CH_TRANSFORMADOR; return 0; }
    if (!strcasecmp(s, "falta") || !strcasecmp(s, "falta_energia")) { *t = CH_FALTA_ENERGIA; return 0; }
    return -1;
}

TipoEquipe tipo_equipe_necessaria(TipoChamado t)
{
    return t == CH_FIO_CAIDO ? EQ_LINHA_VIVA : EQ_REDE;
}

void copiar_nome(char *dst, const char *src)
{
    size_t n = strlen(src);
    if (n >= TAM_NOME) n = TAM_NOME - 1;
    memcpy(dst, src, n);
    dst[n] = '\0';
}

void imprimir_instalacao(const Instalacao *i)
{
    printf("  UC %llu | %s | %s | %s\n", i->uc, i->titular,
           str_tipo_inst(i->tipo), str_status_inst(i->status));
}

void imprimir_chamado(const Chamado *c)
{
    printf("  #%lu | UC %llu | %s | urgência %d | %s | equipe: %s\n", c->id, c->uc,
           str_tipo_chamado(c->tipo), c->urgencia, str_status_chamado(c->status),
           c->equipe[0] ? c->equipe : "-");
}

void imprimir_equipe(const Equipe *e)
{
    printf("  %s | %s | %s", e->nome, str_tipo_equipe(e->tipo), str_status_equipe(e->status));
    if (e->chamado)
        printf(" -> chamado #%lu (UC %llu, %s)", e->chamado->id, e->chamado->uc,
               str_tipo_chamado(e->chamado->tipo));
    printf("\n");
}
