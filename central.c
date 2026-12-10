#include "central.h"
#include <stdlib.h>
#include <string.h>

int central_init(Central *c)
{
    if (reg_init(&c->inst) != 0) return -1;
    if (cc_init(&c->chamados) != 0) { reg_destroy(&c->inst); return -1; }
    eqr_init(&c->equipes);
    hist_init(&c->hist);
    return 0;
}

void central_destroy(Central *c)
{
    hist_destroy(&c->hist);
    eqr_destroy(&c->equipes);
    cc_destroy(&c->chamados);
    reg_destroy(&c->inst);
}

void central_abrir_chamado(Central *c, unsigned long long uc, TipoChamado tipo)
{
    Instalacao *inst = reg_buscar(&c->inst, uc);
    if (!inst) { printf("Erro: UC %llu não está cadastrada.\n", uc); return; }

    if (inst->ativo) {                         /* cliente ligou de novo */
        Chamado *ch = inst->ativo;
        INFO("Esta instalação já possui o chamado #%lu (%s, %s). Nenhum chamado duplicado foi aberto.\n",
             ch->id, str_tipo_chamado(ch->tipo), str_status_chamado(ch->status));
        if (ch->status == CH_ABERTO) {
            int u = urgencia_chamado(tipo, inst->tipo);
            if (u < ch->urgencia) {            /* nova informação mais grave */
                if (cc_promover(&c->chamados, ch, tipo, u) != 0) { printf("Erro: sem memória.\n"); return; }
                INFO("A nova informação (%s) elevou a urgência do chamado #%lu para %d.\n",
                     str_tipo_chamado(tipo), ch->id, u);
            }
        } else {
            INFO("Equipe a caminho/atendendo: %s.\n", ch->equipe);
        }
        return;
    }

    Chamado *ch = chamado_novo(&c->chamados, uc, tipo, urgencia_chamado(tipo, inst->tipo));
    if (!ch) { printf("Erro: sem memória.\n"); return; }
    if (cc_inserir(&c->chamados, ch) != 0) { free(ch); printf("Erro: sem memória.\n"); return; }
    inst->ativo = ch;
    reg_marcar_sem_energia(&c->inst, inst);
    INFO("Chamado #%lu aberto para a UC %llu (%s, urgência %d). Informe ao cliente que a solicitação foi registrada.\n",
         ch->id, uc, str_tipo_chamado(tipo), ch->urgencia);
}

void central_cancelar_chamado(Central *c, unsigned long long uc)
{
    Instalacao *inst = reg_buscar(&c->inst, uc);
    if (!inst) { printf("Erro: UC %llu não está cadastrada.\n", uc); return; }
    Chamado *ch = inst->ativo;
    if (!ch) { printf("Erro: a UC %llu não possui chamado ativo.\n", uc); return; }
    if (ch->status != CH_ABERTO) {
        printf("Erro: o chamado #%lu já está em atendimento (use 'encerrar').\n", ch->id);
        return;
    }
    cc_remover(&c->chamados, ch);
    ch->status = CH_CANCELADO;
    inst->ativo = NULL;
    reg_marcar_com_energia(&c->inst, inst);
    hist_registrar(&c->hist, ch);
    INFO("Chamado #%lu cancelado e registrado no histórico.\n", ch->id);
}

void central_proximo(Central *c)
{
    Chamado *ch = cc_proximo(&c->chamados);
    if (!ch) { printf("  Nenhum chamado pendente.\n"); return; }
    printf("Próximo chamado:\n");
    imprimir_chamado(ch);
}

int central_despachar(Central *c)
{
    /* Candidato de cada tipo de equipe: o chamado mais urgente que exige esse tipo,
     * considerado somente se houver equipe desse tipo disponível. Despacha-se o
     * melhor candidato; assim, falta de um tipo de equipe não trava o outro. */
    Chamado *melhor = NULL;
    for (int t = 0; t < EQ_NUM_TIPOS; t++) {
        if (!c->equipes.disp[t].n) continue;
        Chamado *x = cc_proximo_tipo(&c->chamados, (TipoEquipe)t);
        if (x && (!melhor || chamado_antes(x, melhor))) melhor = x;
    }
    if (!melhor) {
        Chamado *ch = cc_proximo(&c->chamados);
        if (!ch) INFO("Nenhum chamado pendente.\n");
        else INFO("Falta de equipe: nenhum chamado pendente tem equipe adequada disponível "
                  "(o mais urgente, #%lu, exige equipe de %s). Os chamados permanecem na Central.\n",
                  ch->id, str_tipo_equipe(tipo_equipe_necessaria(ch->tipo)));
        return 0;
    }
    TipoEquipe te = tipo_equipe_necessaria(melhor->tipo);
    Chamado *ch = cc_extrair_tipo(&c->chamados, te);   /* mesmo nó: só ponteiros mudam */
    Equipe *eq = eqr_reservar(&c->equipes, te);
    ch->status = CH_EM_ATENDIMENTO;
    copiar_nome(ch->equipe, eq->nome);
    eq->status = EQ_EM_ATENDIMENTO;
    eq->chamado = ch;
    INFO("Chamado #%lu (UC %llu, urgência %d) despachado para %s.\n", ch->id, ch->uc, ch->urgencia, eq->nome);
    return 1;
}

void central_encerrar(Central *c, const char *nome_equipe)
{
    Equipe *eq = eqr_buscar(&c->equipes, nome_equipe);
    if (!eq) { printf("Erro: equipe '%s' não existe.\n", nome_equipe); return; }
    Chamado *ch = eq->chamado;
    if (!ch) { printf("Erro: %s não está em atendimento.\n", eq->nome); return; }

    ch->status = CH_CONCLUIDO;
    Instalacao *inst = reg_buscar(&c->inst, ch->uc);
    if (inst) {
        inst->ativo = NULL;
        reg_marcar_com_energia(&c->inst, inst);
    }
    eq->chamado = NULL;
    eq->status = EQ_DISPONIVEL;
    eqr_liberar(&c->equipes, eq);              /* vai para o fim da fila de disponíveis */
    hist_registrar(&c->hist, ch);
    INFO("Chamado #%lu concluído por %s. Energia restabelecida na UC %llu.\n", ch->id, eq->nome, ch->uc);
}

void central_equipe_da_instalacao(Central *c, unsigned long long uc)
{
    Instalacao *inst = reg_buscar(&c->inst, uc);
    if (!inst) { printf("Erro: UC %llu não está cadastrada.\n", uc); return; }
    Chamado *ch = inst->ativo;
    if (!ch) { printf("  A UC %llu não possui chamado ativo.\n", uc); return; }
    if (ch->status == CH_ABERTO) {
        printf("  Chamado #%lu ainda aguarda despacho.\n", ch->id);
        return;
    }
    Equipe *eq = eqr_buscar(&c->equipes, ch->equipe);
    if (eq) imprimir_equipe(eq);
}

void central_resumo(const Central *c)
{
    size_t disp = 0;
    for (int t = 0; t < EQ_NUM_TIPOS; t++) disp += c->equipes.disp[t].n;
    printf("Instalações: %zu (sem energia: %zu)\n", c->inst.n, c->inst.n_sem);
    printf("Chamados pendentes: %zu | Histórico: %zu\n", cc_tamanho(&c->chamados), c->hist.n);
    printf("Equipes: %zu (disponíveis: %zu, em atendimento: %zu)\n",
           c->equipes.total, disp, c->equipes.total - disp);
}
