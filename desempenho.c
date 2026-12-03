#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "desempenho.h"

/* 100 buscas levam so alguns microssegundos e o clock() enxerga apenas
   milissegundos. Por isso cada teste repete as 100 buscas ate completar pelo
   menos este tempo, e o valor da tabela e a media de UMA rodada de 100 buscas. */
#define TEMPO_MINIMO_MS      200.0
#define RODADAS_POR_CHECAGEM 50

typedef enum { METODO_INDICE, METODO_BINARIA } Metodo;

/* rand() no Windows so chega a 32767. Juntamos dois sorteios para
   conseguir sortear qualquer posicao entre os ~550 mil registros. */
static unsigned long aleatorio(unsigned long n)
{
    return ((((unsigned long)rand()) << 15) | (unsigned long)rand()) % n;
}

/* ------------------------------------------------------------------ */
/* Geracao das chaves                                                  */
/* ------------------------------------------------------------------ */

/* Sorteia registros do conjunto de dados e usa o User_ID deles
   (assim as chaves aleatorias sempre existem). */
static int gerar_chaves_aleatorias(const Dados *vet, int total, long *chaves, int qtd)
{
    for (int i = 0; i < qtd; i++)
        chaves[i] = vet[aleatorio((unsigned long)total)].User_ID;
    return qtd;
}

/* Pega 'qtd' User_ID existentes e consecutivos (em ordem crescente, sem
   repetir), a partir de um ponto sorteado. O vetor esta ordenado, entao os
   User_ID iguais ficam um do lado do outro. */
static int gerar_chaves_sequenciais(const Dados *vet, int total, long *chaves, int qtd)
{
    int distintas = 0;
    for (int i = 0; i < total; i++)
        if (i == 0 || vet[i].User_ID != vet[i - 1].User_ID) distintas++;

    long *lista = (long *)malloc((size_t)distintas * sizeof(long));
    if (lista == NULL) return 0;

    int k = 0;
    for (int i = 0; i < total; i++)
        if (i == 0 || vet[i].User_ID != vet[i - 1].User_ID) lista[k++] = vet[i].User_ID;

    if (qtd > distintas) qtd = distintas;
    int inicio = (distintas > qtd) ? (int)aleatorio((unsigned long)(distintas - qtd + 1)) : 0;

    for (int i = 0; i < qtd; i++)
        chaves[i] = lista[inicio + i];

    free(lista);
    return qtd;
}

/* ------------------------------------------------------------------ */
/* Execucao das buscas                                                 */
/* ------------------------------------------------------------------ */

/* Faz uma rodada: busca todas as chaves com o metodo escolhido.
   Soma as comparacoes em *comparacoes e devolve a soma das posicoes achadas
   (so para o compilador nao descartar as buscas). */
static long long executar_rodada(Metodo metodo, const Dados *vet, int total, const Indice *idx,
                                 const long *chaves, int qtd, long long *comparacoes,
                                 int *encontradas)
{
    long long soma = 0;
    int ok = 0;

    for (int i = 0; i < qtd; i++) {
        if (metodo == METODO_INDICE) {
            EntradaIndice e;
            if (Indice_buscar(idx, chaves[i], &e, comparacoes)) {
                ok++;
                soma += e.posicao;
            }
        } else {
            int pos = Busca_binaria(vet, total, chaves[i], comparacoes);
            if (pos >= 0) {
                ok++;
                soma += pos;
            }
        }
    }

    *encontradas = ok;
    return soma;
}

/* Mede um teste: repete a rodada ate passar de TEMPO_MINIMO_MS e calcula a media. */
static void medir(Metodo metodo, const Dados *vet, int total, const Indice *idx,
                  const long *chaves, int qtd, Resultado *r)
{
    long long comparacoes = 0;
    int encontradas = 0;
    long repeticoes = 0;
    volatile unsigned long long sorvedouro = 0;
    double decorrido_ms;

    clock_t inicio = clock();
    do {
        for (int k = 0; k < RODADAS_POR_CHECAGEM; k++) {
            sorvedouro += (unsigned long long)executar_rodada(metodo, vet, total, idx, chaves, qtd,
                                                              &comparacoes, &encontradas);
            repeticoes++;
        }
        decorrido_ms = 1000.0 * (double)(clock() - inicio) / (double)CLOCKS_PER_SEC;
    } while (decorrido_ms < TEMPO_MINIMO_MS);

    r->comparacoes = comparacoes / repeticoes;      /* total de UMA rodada de 100 buscas */
    r->tempo_ms = decorrido_ms / (double)repeticoes;
    r->repeticoes = repeticoes;
    r->chaves = qtd;
    r->encontradas = encontradas;
    (void)sorvedouro;
}

/* Confere (fora da medicao) se o indice e a pesquisa binaria acham a mesma
   chave: a posicao da binaria tem que cair dentro do grupo indicado pelo indice. */
static int conferir(const Dados *vet, int total, const Indice *idx, const long *chaves, int qtd)
{
    for (int i = 0; i < qtd; i++) {
        EntradaIndice e;
        int pos = Busca_binaria(vet, total, chaves[i], NULL);

        if (!Indice_buscar(idx, chaves[i], &e, NULL) || pos < 0) return 0;
        if (pos < e.posicao || pos >= e.posicao + e.quantidade) return 0;
    }
    return 1;
}

int Executar_testes(const Dados *vet, int total, const Indice *idx, Resultado res[NUM_TESTES])
{
    long aleatorias[NUM_CHAVES];
    long sequenciais[NUM_CHAVES];

    if (vet == NULL || idx == NULL || total <= 0) return 1;

    srand((unsigned)time(NULL));

    int qtd_aleatorias = gerar_chaves_aleatorias(vet, total, aleatorias, NUM_CHAVES);
    int qtd_sequenciais = gerar_chaves_sequenciais(vet, total, sequenciais, NUM_CHAVES);
    if (qtd_aleatorias <= 0 || qtd_sequenciais <= 0) return 1;

    printf("Chaves aleatorias (5 primeiras): ");
    for (int i = 0; i < 5 && i < qtd_aleatorias; i++) printf("%ld ", aleatorias[i]);
    printf("\nChaves sequenciais: de %ld ate %ld (%d User_ID existentes e consecutivos)\n",
           sequenciais[0], sequenciais[qtd_sequenciais - 1], qtd_sequenciais);

    if (!conferir(vet, total, idx, aleatorias, qtd_aleatorias) ||
        !conferir(vet, total, idx, sequenciais, qtd_sequenciais)) {
        printf("ERRO: o indice e a pesquisa binaria nao acharam a mesma posicao!\n");
        return 1;
    }
    printf("Conferencia: indice e pesquisa binaria concordam em todas as chaves.\n\n");

    const char *nome_carga[2] = { "Aleatoria", "Sequencial" };

    for (int c = 0; c < 2; c++) {
        const long *chaves = (c == 0) ? aleatorias : sequenciais;
        int qtd = (c == 0) ? qtd_aleatorias : qtd_sequenciais;

        for (int m = 0; m < 2; m++) {
            Resultado *r = &res[c * 2 + m];
            Metodo metodo = (m == 0) ? METODO_INDICE : METODO_BINARIA;

            if (metodo == METODO_INDICE)
                snprintf(r->metodo, sizeof(r->metodo), "Estrutura de Indice (%s)", Indice_nome());
            else
                snprintf(r->metodo, sizeof(r->metodo), "Pesquisa Binaria");
            snprintf(r->carga, sizeof(r->carga), "%s", nome_carga[c]);

            printf("  Medindo: %s / %s...\n", r->metodo, r->carga);
            fflush(stdout);
            medir(metodo, vet, total, idx, chaves, qtd, r);
        }
    }
    return 0;
}

/* ------------------------------------------------------------------ */
/* Tabela comparativa                                                  */
/* ------------------------------------------------------------------ */

#define LARG_METODO 34
#define LARG_CARGA  26
#define LARG_ACESSO 29
#define LARG_TEMPO  22

static void tracos(int n)
{
    for (int i = 0; i < n + 2; i++) putchar('-');
}

static void linha_tabela(void)
{
    putchar('+'); tracos(LARG_METODO);
    putchar('+'); tracos(LARG_CARGA);
    putchar('+'); tracos(LARG_ACESSO);
    putchar('+'); tracos(LARG_TEMPO);
    printf("+\n");
}

void Exibir_tabela(const Resultado res[NUM_TESTES])
{
    int todas_ok = 1;
    long rep_min = res[0].repeticoes;
    long rep_max = res[0].repeticoes;

    linha_tabela();
    printf("| %-*s | %-*s | %-*s | %-*s |\n",
           LARG_METODO, "Metodo de Pesquisa",
           LARG_CARGA,  "Tipo de Carga (100 chaves)",
           LARG_ACESSO, "Numero de Acessos/Comparacoes",
           LARG_TEMPO,  "Tempo de Execucao (ms)");
    linha_tabela();

    for (int i = 0; i < NUM_TESTES; i++) {
        printf("| %-*s | %-*s | %*lld | %*.4f |\n",
               LARG_METODO, res[i].metodo,
               LARG_CARGA,  res[i].carga,
               LARG_ACESSO, res[i].comparacoes,
               LARG_TEMPO,  res[i].tempo_ms);
        linha_tabela();
        if (res[i].encontradas != res[i].chaves) todas_ok = 0;
        if (res[i].repeticoes < rep_min) rep_min = res[i].repeticoes;
        if (res[i].repeticoes > rep_max) rep_max = res[i].repeticoes;
    }

    printf("\nAcessos/Comparacoes: total das %d buscas (itens da lista do bucket na Tabela Hash\n"
           "ou posicoes do vetor examinadas na pesquisa binaria ate achar a chave).\n", NUM_CHAVES);
    printf("Tempo: media de uma rodada de %d buscas, repetida por pelo menos %.0f ms\n"
           "(medido com clock() de <time.h>; %ld a %ld repeticoes por teste).\n",
           NUM_CHAVES, TEMPO_MINIMO_MS, rep_min, rep_max);
    printf("A pesquisa binaria para ao achar um registro com a chave (o User_ID se repete).\n");
    if (todas_ok)
        printf("Chaves encontradas: todas, nos 4 testes.\n");
    else
        printf("ATENCAO: alguma chave nao foi encontrada em pelo menos um teste!\n");
}
