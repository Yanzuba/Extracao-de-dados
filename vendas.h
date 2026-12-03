#ifndef VENDAS_H
#define VENDAS_H

#include <stdio.h>

/* ------------------------------------------------------------------ */
/* Nomes dos arquivos usados no trabalho                               */
/* ------------------------------------------------------------------ */
#define ARQ_CSV      "train.csv"             /* base original (Kaggle)            */
#define ARQ_BIN      "dados_completos.bin"   /* binario na ordem do CSV           */
#define ARQ_ORDENADO "dados_ordenados.bin"   /* binario ordenado por User_ID      */

/* ------------------------------------------------------------------ */
/* Registro                                                            */
/* ------------------------------------------------------------------ */
typedef struct {
    long User_ID;
    char Product_ID[15];
    char Gender;
    char Age[10];
    int Occupation;
    char City_Category;
    char Stay_In_Current_City_Years[5];
    int Marital_Status;
    int Product_Category_1;
    int Product_Category_2;   /* 0 = campo vazio no CSV */
    int Product_Category_3;   /* 0 = campo vazio no CSV */
    int Purchase;
} Dados;

/* ------------------------------------------------------------------ */
/* ETAPA 1: carga e persistencia                                       */
/* ------------------------------------------------------------------ */

/* Le o CSV e grava todos os registros, em sequencia, no binario.
   Retorna 0 em sucesso e 1 em erro. */
int Leitura_Gravacao_Dados(const char *nome_csv, const char *nome_bin);

/* Carrega um arquivo binario inteiro para a RAM (malloc).
   Preenche *total_registros. Retorna NULL em erro (quem chamou da free). */
Dados* Carregar_dados(const char *nome_bin, int *total_registros);

/* Grava um vetor de registros em um arquivo binario. Retorna 0 em sucesso. */
int Gravar_dados(const char *nome_bin, const Dados *vet, int total);

/* Le o registro numero 'posicao' (0 = primeiro) de um binario ja aberto
   em "rb". Usado pelo indice para ir direto ao registro. Retorna 0 em sucesso. */
int Ler_registro(FILE *arq, long posicao, Dados *saida);

/* 1 se o arquivo existe, 0 se nao. */
int Arquivo_existe(const char *nome);

/* ------------------------------------------------------------------ */
/* ETAPA 2: ordenacao por User_ID                                      */
/* ------------------------------------------------------------------ */

/* Insertion Sort por User_ID (estavel). Mostra o progresso na tela. */
void insertionSort(Dados arr[], int n);

/* 1 se o vetor esta em ordem crescente de User_ID, 0 se nao. */
int Esta_ordenado(const Dados arr[], int n);

/* ETAPA 4: pesquisa binaria por User_ID no vetor ORDENADO.
   Retorna a posicao de UM registro com essa chave (como o User_ID se repete,
   nao e necessariamente o primeiro) ou -1 se nao achou.
   Cada posicao examinada (arr[meio]) soma 1 em *comparacoes (pode ser NULL). */
int Busca_binaria(const Dados arr[], int n, long chave, long long *comparacoes);

/* Faz TUDO da etapa 1 + 2: CSV -> ARQ_BIN -> RAM -> insertionSort -> ARQ_ORDENADO.
   Retorna o vetor ordenado em RAM (ou NULL em erro). Demora varios minutos. */
Dados* Gerar_arquivo_ordenado(const char *nome_csv, int *total_registros);

#endif
