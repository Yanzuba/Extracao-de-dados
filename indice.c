#include <stdio.h>
#include <stdlib.h>
#include "indice.h"

/* ================================================================== */
/*  TABELA HASH COM ENCADEAMENTO (LISTA ENCADEADA)                     */
/*                                                                     */
/*  - A tabela e um vetor de ponteiros; cada posicao (bucket) aponta   */
/*    para o inicio de uma lista encadeada de entradas.                */
/*  - Funcao hash: User_ID % tamanho (tamanho e um numero primo).      */
/*  - Colisao: a nova entrada entra no inicio da lista do bucket.      */
/*  - A tabela tem o dobro de buckets em relacao ao numero de chaves   */
/*    (fator de carga <= 0,5), o que mantem as listas curtas.          */
/* ================================================================== */

typedef struct NoHash {
    EntradaIndice entrada;
    struct NoHash *prox;
} NoHash;

struct Indice {
    NoHash **tabela;
    int tamanho;   /* numero de buckets (primo) */
    int total;     /* chaves inseridas          */
};

static int eh_primo(int n)
{
    if (n < 2) return 0;
    for (int d = 2; (long)d * d <= n; d++)
        if (n % d == 0) return 0;
    return 1;
}

static int proximo_primo(int n)
{
    while (!eh_primo(n)) n++;
    return n;
}

static int funcao_hash(const Indice *idx, long chave)
{
    return (int)((unsigned long)chave % (unsigned long)idx->tamanho);
}

Indice* Indice_criar(int capacidade)
{
    Indice *idx = (Indice *)malloc(sizeof(Indice));
    if (idx == NULL) return NULL;

    if (capacidade < 16) capacidade = 16;
    idx->tamanho = proximo_primo(capacidade * 2); /* fator de carga <= 0,5 */
    idx->total = 0;
    idx->tabela = (NoHash **)calloc((size_t)idx->tamanho, sizeof(NoHash *));
    if (idx->tabela == NULL) {
        free(idx);
        return NULL;
    }
    return idx;
}

int Indice_inserir(Indice *idx, long chave, long posicao, int quantidade)
{
    if (idx == NULL) return -1;

    int h = funcao_hash(idx, chave);

    for (NoHash *p = idx->tabela[h]; p != NULL; p = p->prox)
        if (p->entrada.chave == chave) return 0; /* chave ja existe */

    NoHash *novo = (NoHash *)malloc(sizeof(NoHash));
    if (novo == NULL) return -1;

    novo->entrada.chave = chave;
    novo->entrada.posicao = posicao;
    novo->entrada.quantidade = quantidade;
    novo->prox = idx->tabela[h];   /* insere no inicio da lista do bucket */
    idx->tabela[h] = novo;
    idx->total++;
    return 1;
}

const char* Indice_nome(void)
{
    return "Tabela Hash";
}

int Indice_buscar(const Indice *idx, long chave, EntradaIndice *saida, long long *comparacoes)
{
    long long c = 0;
    int achou = 0;

    if (idx != NULL) {
        for (const NoHash *p = idx->tabela[funcao_hash(idx, chave)]; p != NULL; p = p->prox) {
            c++;                               /* mais um item da lista examinado */
            if (p->entrada.chave == chave) {
                if (saida) *saida = p->entrada;
                achou = 1;
                break;
            }
        }
    }

    if (comparacoes) *comparacoes += c;
    return achou;
}

int Indice_total(const Indice *idx)
{
    return idx ? idx->total : 0;
}

void Indice_imprimir_info(const Indice *idx)
{
    int maior_cadeia = 0, usados = 0;

    if (idx != NULL) {
        for (int i = 0; i < idx->tamanho; i++) {
            int tam = 0;
            for (const NoHash *p = idx->tabela[i]; p != NULL; p = p->prox) tam++;
            if (tam > 0) usados++;
            if (tam > maior_cadeia) maior_cadeia = tam;
        }
    }

    printf("Estrutura: Tabela Hash (encadeamento) | chaves distintas: %d | buckets: %d "
           "(%d usados) | maior cadeia: %d\n",
           Indice_total(idx), idx ? idx->tamanho : 0, usados, maior_cadeia);
}

void Indice_liberar(Indice *idx)
{
    if (idx == NULL) return;

    for (int i = 0; i < idx->tamanho; i++) {
        NoHash *p = idx->tabela[i];
        while (p != NULL) {
            NoHash *prox = p->prox;
            free(p);
            p = prox;
        }
    }
    free(idx->tabela);
    free(idx);
}

/* ================================================================== */
/*  ETAPA 3: construcao do indice                                      */
/* ================================================================== */

Indice* Construir_indice(const Dados *vet, int total)
{
    /* 1) Conta quantos User_ID distintos existem (o vetor esta ordenado,
          entao os repetidos ficam um do lado do outro). */
    int distintas = 0;
    for (int i = 0; i < total; i++)
        if (i == 0 || vet[i].User_ID != vet[i - 1].User_ID) distintas++;

    Indice *idx = Indice_criar(distintas);
    if (idx == NULL) {
        printf("Erro de alocacao de memoria ao criar o indice!\n");
        return NULL;
    }

    /* 2) Insere UMA entrada por User_ID: posicao do 1o registro e quantidade. */
    int i = 0;
    while (i < total) {
        int j = i + 1;
        while (j < total && vet[j].User_ID == vet[i].User_ID) j++;

        if (Indice_inserir(idx, vet[i].User_ID, i, j - i) < 0) {
            printf("Erro de alocacao de memoria ao inserir no indice!\n");
            Indice_liberar(idx);
            return NULL;
        }
        i = j;
    }
    return idx;
}
