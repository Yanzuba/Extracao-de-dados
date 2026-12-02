#include <stdio.h>
#include <stdlib.h>
#include "indice.h"

#if defined(INDICE_AVL) && defined(INDICE_HASH)
    #error "Defina apenas UMA estrutura: INDICE_AVL ou INDICE_HASH (veja indice.h)"
#endif

/* ================================================================== */
/*  OPCAO 1: ARVORE AVL                                                */
/* ================================================================== */
#ifdef INDICE_AVL

typedef struct No {
    EntradaIndice entrada;
    int altura;
    struct No *esq;
    struct No *dir;
} No;

struct Indice {
    No *raiz;
    int total;
};

static int altura(const No *n)
{
    return n ? n->altura : 0;
}

static int maior(int a, int b)
{
    return a > b ? a : b;
}

static void atualizar_altura(No *n)
{
    n->altura = 1 + maior(altura(n->esq), altura(n->dir));
}

static No* rotacao_direita(No *y)
{
    No *x = y->esq;
    y->esq = x->dir;
    x->dir = y;
    atualizar_altura(y);
    atualizar_altura(x);
    return x;
}

static No* rotacao_esquerda(No *x)
{
    No *y = x->dir;
    x->dir = y->esq;
    y->esq = x;
    atualizar_altura(x);
    atualizar_altura(y);
    return y;
}

static No* balancear(No *n)
{
    atualizar_altura(n);
    int fb = altura(n->esq) - altura(n->dir); /* fator de balanceamento */

    if (fb > 1) {                                        /* pesado a esquerda */
        if (altura(n->esq->esq) < altura(n->esq->dir))   /* caso esquerda-direita */
            n->esq = rotacao_esquerda(n->esq);
        return rotacao_direita(n);
    }
    if (fb < -1) {                                       /* pesado a direita */
        if (altura(n->dir->dir) < altura(n->dir->esq))   /* caso direita-esquerda */
            n->dir = rotacao_direita(n->dir);
        return rotacao_esquerda(n);
    }
    return n;
}

/* resultado: 1 = inseriu, 0 = chave repetida, -1 = sem memoria */
static No* inserir_no(No *n, const EntradaIndice *e, int *resultado)
{
    if (n == NULL) {
        No *novo = (No *)malloc(sizeof(No));
        if (novo == NULL) {
            *resultado = -1;
            return NULL;
        }
        novo->entrada = *e;
        novo->altura = 1;
        novo->esq = NULL;
        novo->dir = NULL;
        *resultado = 1;
        return novo;
    }

    if (e->chave < n->entrada.chave)
        n->esq = inserir_no(n->esq, e, resultado);
    else if (e->chave > n->entrada.chave)
        n->dir = inserir_no(n->dir, e, resultado);
    else {
        *resultado = 0; /* chave ja existe */
        return n;
    }
    return balancear(n);
}

static void liberar_no(No *n)
{
    if (n == NULL) return;
    liberar_no(n->esq);
    liberar_no(n->dir);
    free(n);
}

Indice* Indice_criar(int capacidade)
{
    (void)capacidade; /* a arvore cresce sozinha, nao precisa do tamanho */
    return (Indice *)calloc(1, sizeof(Indice));
}

int Indice_inserir(Indice *idx, long chave, long posicao, int quantidade)
{
    if (idx == NULL) return -1;

    EntradaIndice e;
    e.chave = chave;
    e.posicao = posicao;
    e.quantidade = quantidade;

    int resultado = 0;
    idx->raiz = inserir_no(idx->raiz, &e, &resultado);
    if (resultado == 1) idx->total++;
    return resultado;
}

const char* Indice_nome(void)
{
    return "Arvore AVL";
}

int Indice_buscar(const Indice *idx, long chave, EntradaIndice *saida, long long *comparacoes)
{
    const No *n = idx ? idx->raiz : NULL;
    long long c = 0;
    int achou = 0;

    while (n != NULL) {
        c++;                                   /* mais um no examinado */
        if (chave < n->entrada.chave)
            n = n->esq;
        else if (chave > n->entrada.chave)
            n = n->dir;
        else {
            if (saida) *saida = n->entrada;
            achou = 1;
            break;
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
    printf("Estrutura: Arvore AVL | chaves distintas: %d | altura: %d\n",
           Indice_total(idx), idx ? altura(idx->raiz) : 0);
}

void Indice_liberar(Indice *idx)
{
    if (idx == NULL) return;
    liberar_no(idx->raiz);
    free(idx);
}

#endif /* INDICE_AVL */


/* ================================================================== */
/*  OPCAO 2: TABELA HASH COM ENCADEAMENTO                              */
/* ================================================================== */
#ifdef INDICE_HASH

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

#endif /* INDICE_HASH */


/* ================================================================== */
/*  ETAPA 3: construcao do indice (igual para as duas estruturas)      */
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
