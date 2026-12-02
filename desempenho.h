#ifndef DESEMPENHO_H
#define DESEMPENHO_H

#include "vendas.h"
#include "indice.h"

#define NUM_CHAVES 100   /* chaves usadas em cada teste            */
#define NUM_TESTES 4     /* 2 metodos x 2 tipos de carga           */

/* Uma linha da tabela comparativa */
typedef struct {
    char metodo[48];          /* "Estrutura de Indice (...)" ou "Pesquisa Binaria" */
    char carga[16];           /* "Aleatoria" ou "Sequencial"                       */
    long long comparacoes;    /* total de acessos/comparacoes das 100 buscas       */
    double tempo_ms;          /* tempo das 100 buscas, em milissegundos            */
    long repeticoes;          /* quantas vezes as 100 buscas foram repetidas       */
    int chaves;               /* quantas chaves foram buscadas                     */
    int encontradas;          /* quantas delas foram encontradas                   */
} Resultado;

/* Etapa 4: roda os 4 testes (nesta ordem em res[]):
     0 = Indice / Aleatoria      1 = Pesquisa Binaria / Aleatoria
     2 = Indice / Sequencial     3 = Pesquisa Binaria / Sequencial
   'vet' precisa estar ordenado por User_ID e 'idx' construido a partir dele.
   Retorna 0 em sucesso. */
int Executar_testes(const Dados *vet, int total, const Indice *idx, Resultado res[NUM_TESTES]);

/* Etapa 5: imprime a tabela comparativa no console. */
void Exibir_tabela(const Resultado res[NUM_TESTES]);

#endif
