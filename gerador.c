/*
 * Gerador de dados FICTÍCIOS para a Central de Despacho.
 * Uso: ./gerador <instalacoes> <equipes> <chamados> [semente] > cenario.txt
 * Produz um arquivo de comandos para ser lido por ./central < cenario.txt
 * Nenhum dado real: nomes sorteados de listas genéricas, UCs sequenciais.
 */
#include <stdio.h>
#include <stdlib.h>

static const char *const NOMES[] = {"Ana", "Bruno", "Carla", "Diego", "Elisa", "Fábio", "Gabriela",
    "Henrique", "Isabela", "João", "Karina", "Lucas", "Marina", "Nelson", "Olívia", "Paulo",
    "Quitéria", "Rafael", "Sofia", "Tiago"};
static const char *const SOBRENOMES[] = {"Silva", "Souza", "Oliveira", "Santos", "Pereira",
    "Costa", "Rodrigues", "Almeida", "Nascimento", "Lima", "Araújo", "Ribeiro", "Carvalho",
    "Gomes", "Martins", "Rocha", "Barbosa", "Moreira", "Cardoso", "Teixeira"};
static const char *const ESSENCIAIS[] = {"Hospital Fictício", "Bomba d'Água", "Semáforo", "Posto de Saúde Fictício"};
static const char *const COMERCIOS[] = {"Padaria", "Mercadinho", "Farmácia", "Oficina", "Papelaria"};
static const char *const INDUSTRIAS[] = {"Metalúrgica", "Frigorífico", "Cerâmica", "Tecelagem"};

static int sorteio(int n) { return rand() % n; }

int main(int argc, char **argv)
{
    if (argc < 4) {
        fprintf(stderr, "Uso: %s <instalacoes> <equipes> <chamados> [semente]\n", argv[0]);
        return 1;
    }
    long n_inst = atol(argv[1]), n_eq = atol(argv[2]), n_ch = atol(argv[3]);
    unsigned semente = argc > 4 ? (unsigned)atol(argv[4]) : 42u;
    if (n_inst < 1 || n_eq < 0 || n_ch < 0) { fprintf(stderr, "Parâmetros inválidos.\n"); return 1; }
    srand(semente);
    const long UC_BASE = 1000000;

    printf("# Cenário FICTÍCIO: %ld instalações, %ld equipes, %ld ligações (semente %u)\n",
           n_inst, n_eq, n_ch, semente);
    printf("silencio on\n");
    for (long i = 0; i < n_inst; i++) {
        int r = sorteio(100);
        if (r < 3)
            printf("inst_add %ld essencial \"%s %ld\"\n", UC_BASE + i, ESSENCIAIS[sorteio(4)], i);
        else if (r < 18)
            printf("inst_add %ld comercial \"%s %s\"\n", UC_BASE + i, COMERCIOS[sorteio(5)], SOBRENOMES[sorteio(20)]);
        else if (r < 23)
            printf("inst_add %ld industrial \"%s %s\"\n", UC_BASE + i, INDUSTRIAS[sorteio(4)], SOBRENOMES[sorteio(20)]);
        else
            printf("inst_add %ld residencial \"%s %s\"\n", UC_BASE + i, NOMES[sorteio(20)], SOBRENOMES[sorteio(20)]);
    }
    for (long e = 1; e <= n_eq; e++)
        printf("equipe_add \"Equipe %02ld\" %s\n", e, sorteio(100) < 30 ? "linha_viva" : "rede");
    printf("silencio off\n");

    static const char *const TIPOS[] = {"fio", "poste", "transformador", "falta"};
    long *ucs = malloc((size_t)(n_ch > 0 ? n_ch : 1) * sizeof *ucs);
    if (!ucs) return 1;
    for (long k = 0; k < n_ch; k++) {
        long uc;
        if (k > 0 && sorteio(100) < 15) uc = ucs[sorteio((int)k)];      /* cliente liga de novo */
        else uc = UC_BASE + (rand() % n_inst);
        ucs[k] = uc;
        int r = sorteio(100);
        const char *t = r < 15 ? TIPOS[0] : r < 35 ? TIPOS[1] : r < 55 ? TIPOS[2] : TIPOS[3];
        printf("chamado_abrir %ld %s\n", uc, t);
        if (k % 20 == 19) printf("chamado_cancelar %ld\n", ucs[sorteio((int)k)]);   /* desistência */
    }
    free(ucs);

    printf("resumo\nchamado_proximo\nchamado_pend 10\ninst_contar_sem_energia\n");
    for (int rodada = 0; rodada < 3; rodada++) {
        printf("despachar_todos\nequipe_atend\n");
        for (long e = 1; e <= n_eq; e++)
            if (sorteio(100) < 60) printf("encerrar \"Equipe %02ld\"\n", e);
    }
    printf("resumo\nhist_ver\nhist_prox\nhist_prox\nhist_ant\nhist_inicio\n");
    printf("cons_equipe \"Equipe 01\"\ncons_cancelados\ncons_tipo fio\ncons_inst %ld\n", UC_BASE);
    printf("inst_sem_energia 5\ninst_tipo essencial 5\nequipe_disp\nsair\n");
    return 0;
}
