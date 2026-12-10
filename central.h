#ifndef CENTRAL_H
#define CENTRAL_H

#include "tipos.h"
#include "instalacoes.h"
#include "chamados.h"
#include "equipes.h"
#include "historico.h"

/* Orquestra os quatro módulos e aplica as regras que cruzam módulos. */
typedef struct {
    RegistroInstalacoes inst;
    CentralChamados chamados;
    RegistroEquipes equipes;
    Historico hist;
} Central;

int  central_init(Central *c);
void central_destroy(Central *c);

void central_abrir_chamado(Central *c, unsigned long long uc, TipoChamado tipo);
void central_cancelar_chamado(Central *c, unsigned long long uc);
void central_proximo(Central *c);
int  central_despachar(Central *c);                 /* 1 = despachou, 0 = não */
void central_encerrar(Central *c, const char *nome_equipe);
void central_equipe_da_instalacao(Central *c, unsigned long long uc);
void central_resumo(const Central *c);

#endif
