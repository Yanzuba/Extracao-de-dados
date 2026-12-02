#ifndef INDICE_H
#define INDICE_H

#include "vendas.h"

/* ------------------------------------------------------------------ */
/* ESCOLHA DA ESTRUTURA DO INDICE (use apenas UMA)                     */
/*   INDICE_AVL  -> Arvore AVL                                         */
/*   INDICE_HASH -> Tabela Hash com encadeamento                       */
/* Troque a linha abaixo, ou compile com -DINDICE_HASH                 */
/* ------------------------------------------------------------------ */
#if !defined(INDICE_AVL) && !defined(INDICE_HASH)
    #define INDICE_AVL
#endif

/* Uma entrada do indice.
   O arquivo esta ordenado por User_ID e o User_ID se repete (um cliente
   tem varias compras), entao o indice guarda UMA entrada por User_ID:
   a posicao do primeiro registro dele e quantos registros seguidos ele tem. */
typedef struct {
    long chave;       /* User_ID                                              */
    long posicao;     /* numero do 1o registro no binario ordenado (0, 1...)  */
    int  quantidade;  /* quantos registros seguidos tem essa chave            */
} EntradaIndice;

/* Tipo opaco: o conteudo muda conforme a estrutura escolhida */
typedef struct Indice Indice;

/* capacidade = numero esperado de chaves (a Hash usa para dimensionar a tabela) */
Indice* Indice_criar(int capacidade);

/* Retorna 1 se inseriu, 0 se a chave ja existia, -1 se faltou memoria. */
int Indice_inserir(Indice *idx, long chave, long posicao, int quantidade);

/* Retorna 1 se achou (e preenche *saida), 0 se nao achou.
   Soma em *comparacoes (pode ser NULL) quantos elementos foram examinados:
   nos visitados na AVL, ou itens da lista do bucket na Hash. */
int Indice_buscar(const Indice *idx, long chave, EntradaIndice *saida, long long *comparacoes);

/* "Arvore AVL" ou "Tabela Hash", conforme a estrutura escolhida acima. */
const char* Indice_nome(void);

/* Numero de chaves distintas no indice. */
int Indice_total(const Indice *idx);

/* Mostra tipo da estrutura e algumas estatisticas (altura, maior cadeia...). */
void Indice_imprimir_info(const Indice *idx);

void Indice_liberar(Indice *idx);

/* ETAPA 3: percorre o vetor JA ORDENADO por User_ID e monta o indice em RAM.
   Retorna NULL em erro. */
Indice* Construir_indice(const Dados *vet, int total);

#endif
