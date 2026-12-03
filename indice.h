#ifndef INDICE_H
#define INDICE_H

#include "vendas.h"

/* ------------------------------------------------------------------ */
/* ESTRUTURA DO INDICE: TABELA HASH COM ENCADEAMENTO (LISTA ENCADEADA) */
/*   Cada posicao (bucket) da tabela guarda o inicio de uma lista      */
/*   encadeada; chaves que caem no mesmo bucket (colisao) ficam na     */
/*   mesma lista.                                                      */
/* ------------------------------------------------------------------ */

/* Uma entrada do indice.
   O arquivo esta ordenado por User_ID e o User_ID se repete (um cliente
   tem varias compras), entao o indice guarda UMA entrada por User_ID:
   a posicao do primeiro registro dele e quantos registros seguidos ele tem. */
typedef struct {
    long chave;       /* User_ID                                              */
    long posicao;     /* numero do 1o registro no binario ordenado (0, 1...)  */
    int  quantidade;  /* quantos registros seguidos tem essa chave            */
} EntradaIndice;

/* Tipo opaco: os detalhes da tabela hash ficam escondidos em indice.c */
typedef struct Indice Indice;

/* capacidade = numero esperado de chaves (usado para dimensionar a tabela) */
Indice* Indice_criar(int capacidade);

/* Retorna 1 se inseriu, 0 se a chave ja existia, -1 se faltou memoria. */
int Indice_inserir(Indice *idx, long chave, long posicao, int quantidade);

/* Retorna 1 se achou (e preenche *saida), 0 se nao achou.
   Soma em *comparacoes (pode ser NULL) quantos itens da lista do bucket
   foram examinados ate achar a chave (ou ate a lista acabar). */
int Indice_buscar(const Indice *idx, long chave, EntradaIndice *saida, long long *comparacoes);

/* Nome da estrutura ("Tabela Hash"), usado nos menus e na tabela comparativa. */
const char* Indice_nome(void);

/* Numero de chaves distintas no indice. */
int Indice_total(const Indice *idx);

/* Mostra estatisticas da tabela (buckets, buckets usados, maior cadeia). */
void Indice_imprimir_info(const Indice *idx);

void Indice_liberar(Indice *idx);

/* ETAPA 3: percorre o vetor JA ORDENADO por User_ID e monta o indice em RAM.
   Retorna NULL em erro. */
Indice* Construir_indice(const Dados *vet, int total);

#endif
