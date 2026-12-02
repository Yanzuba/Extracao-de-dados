#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "vendas.h"

/* ================================================================== */
/* ETAPA 1: CSV -> arquivo binario                                     */
/* ================================================================== */

/* Copia texto para um vetor de char sem estourar o tamanho e sempre
   terminando com '\0' (no lugar do strncpy). */
static void copiar_texto(char *destino, size_t tamanho, const char *origem)
{
    size_t n = strlen(origem);
    if (n > tamanho - 1) n = tamanho - 1;
    memcpy(destino, origem, n);
    destino[n] = '\0';
}

int Leitura_Gravacao_Dados(const char *nome_csv, const char *nome_bin)
{
    FILE *csv_arquivo = fopen(nome_csv, "r");
    if (csv_arquivo == NULL) {
        printf("Erro ao abrir o arquivo %s! Verifique se ele esta na mesma pasta.\n", nome_csv);
        return 1;
    }

    FILE *bin_arquivo = fopen(nome_bin, "wb");
    if (bin_arquivo == NULL) {
        printf("Erro ao criar o arquivo binario %s!\n", nome_bin);
        fclose(csv_arquivo);
        return 1;
    }

    char linha[1024];
    if (fgets(linha, sizeof(linha), csv_arquivo) == NULL) { /* pula o cabecalho */
        printf("Erro: o arquivo %s esta vazio!\n", nome_csv);
        fclose(csv_arquivo);
        fclose(bin_arquivo);
        return 1;
    }

    int registros_gravados = 0;

    while (fgets(linha, sizeof(linha), csv_arquivo) != NULL) {
        /* Remove quebra de linha no final (\r ou \n) */
        linha[strcspn(linha, "\r\n")] = '\0';
        if (linha[0] == '\0') continue; /* ignora linha em branco */

        Dados v = {0}; /* Zera toda a struct de uma vez */

        char *ptr = linha;
        char *campo;
        int col = 0;

        /* Quebra a linha nas virgulas preservando campos vazios */
        while ((campo = ptr) != NULL) {
            char *virgula = strchr(ptr, ',');
            if (virgula != NULL) {
                *virgula = '\0';
                ptr = virgula + 1;
            } else {
                ptr = NULL;
            }

            switch (col) {
                case 0:  v.User_ID = atol(campo); break;
                case 1:  copiar_texto(v.Product_ID, sizeof(v.Product_ID), campo); break;
                case 2:  v.Gender = campo[0]; break;
                case 3:  copiar_texto(v.Age, sizeof(v.Age), campo); break;
                case 4:  v.Occupation = atoi(campo); break;
                case 5:  v.City_Category = campo[0]; break;
                case 6:  copiar_texto(v.Stay_In_Current_City_Years,
                                      sizeof(v.Stay_In_Current_City_Years), campo); break;
                case 7:  v.Marital_Status = atoi(campo); break;
                case 8:  v.Product_Category_1 = atoi(campo); break;
                case 9:  v.Product_Category_2 = atoi(campo); break; /* vazio -> 0 */
                case 10: v.Product_Category_3 = atoi(campo); break; /* vazio -> 0 */
                case 11: v.Purchase = atoi(campo); break;
            }
            col++;
        }

        if (fwrite(&v, sizeof(Dados), 1, bin_arquivo) != 1) {
            printf("Erro ao gravar no arquivo binario %s!\n", nome_bin);
            fclose(csv_arquivo);
            fclose(bin_arquivo);
            return 1;
        }
        registros_gravados++;
    }

    fclose(csv_arquivo);
    fclose(bin_arquivo);

    printf("Sucesso! %d registros gravados em %s.\n", registros_gravados, nome_bin);
    return 0;
}

Dados* Carregar_dados(const char *nome_bin, int *total_registros)
{
    *total_registros = 0;

    FILE *arq = fopen(nome_bin, "rb");
    if (arq == NULL) {
        printf("Erro ao abrir o arquivo %s!\n", nome_bin);
        return NULL;
    }

    fseek(arq, 0, SEEK_END);
    long tamanho = ftell(arq);
    rewind(arq);

    if (tamanho <= 0 || tamanho % (long)sizeof(Dados) != 0) {
        printf("Erro: %s esta vazio ou corrompido (tamanho invalido).\n", nome_bin);
        fclose(arq);
        return NULL;
    }

    int total = (int)(tamanho / (long)sizeof(Dados));

    Dados *vendas = (Dados *)malloc((size_t)total * sizeof(Dados));
    if (vendas == NULL) {
        printf("Erro de alocacao de memoria!\n");
        fclose(arq);
        return NULL;
    }

    if (fread(vendas, sizeof(Dados), (size_t)total, arq) != (size_t)total) {
        printf("Erro ao ler os registros de %s!\n", nome_bin);
        free(vendas);
        fclose(arq);
        return NULL;
    }
    fclose(arq);

    *total_registros = total;
    return vendas;
}

int Gravar_dados(const char *nome_bin, const Dados *vet, int total)
{
    FILE *arq = fopen(nome_bin, "wb");
    if (arq == NULL) {
        printf("Erro ao criar o arquivo %s!\n", nome_bin);
        return 1;
    }

    if (fwrite(vet, sizeof(Dados), (size_t)total, arq) != (size_t)total) {
        printf("Erro ao gravar em %s!\n", nome_bin);
        fclose(arq);
        return 1;
    }

    fclose(arq);
    return 0;
}

int Ler_registro(FILE *arq, long posicao, Dados *saida)
{
    if (arq == NULL || saida == NULL || posicao < 0) return 1;
    if (fseek(arq, posicao * (long)sizeof(Dados), SEEK_SET) != 0) return 1;
    if (fread(saida, sizeof(Dados), 1, arq) != 1) return 1;
    return 0;
}

int Arquivo_existe(const char *nome)
{
    FILE *arq = fopen(nome, "rb");
    if (arq == NULL) return 0;
    fclose(arq);
    return 1;
}

/* ================================================================== */
/* ETAPA 2: ordenacao por User_ID                                      */
/* ================================================================== */

void insertionSort(Dados arr[], int n)
{
    int passo = n / 100;           /* so para mostrar o progresso (a cada 1%) */
    if (passo < 1) passo = 1;
    time_t inicio = time(NULL);

    for (int i = 1; i < n; ++i) {
        Dados key = arr[i]; /* A chave agora e uma struct inteira */
        int j = i - 1;

        /* Comparamos o User_ID do elemento anterior com o User_ID da chave */
        while (j >= 0 && arr[j].User_ID > key.User_ID) {
            arr[j + 1] = arr[j];
            j = j - 1;
        }
        arr[j + 1] = key;

        if (i % passo == 0) {
            printf("\r  Ordenando... %3d%%  (%.0f s)", (int)((long long)i * 100 / n),
                   difftime(time(NULL), inicio));
            fflush(stdout);
        }
    }
    printf("\r  Ordenando... 100%%  (%.0f s)\n", difftime(time(NULL), inicio));
}

int Esta_ordenado(const Dados arr[], int n)
{
    for (int i = 1; i < n; i++) {
        if (arr[i - 1].User_ID > arr[i].User_ID) return 0;
    }
    return 1;
}

/* ================================================================== */
/* ETAPA 4: pesquisa binaria (referencia para comparar com o indice)   */
/* ================================================================== */

int Busca_binaria(const Dados arr[], int n, long chave, long long *comparacoes)
{
    int inicio = 0;
    int fim = n - 1;
    int achou = -1;
    long long c = 0;

    while (inicio <= fim) {
        int meio = inicio + (fim - inicio) / 2;
        c++;                                   /* 1 acesso ao registro do meio */

        if (arr[meio].User_ID == chave) {
            achou = meio;
            break;
        }
        if (arr[meio].User_ID < chave)
            inicio = meio + 1;
        else
            fim = meio - 1;
    }

    if (comparacoes) *comparacoes += c;
    return achou;
}

Dados* Gerar_arquivo_ordenado(const char *nome_csv, int *total_registros)
{
    *total_registros = 0;

    printf("[Etapa 1] Convertendo %s para binario...\n", nome_csv);
    if (Leitura_Gravacao_Dados(nome_csv, ARQ_BIN) != 0) return NULL;

    printf("[Etapa 1] Carregando %s para a RAM...\n", ARQ_BIN);
    Dados *vendas = Carregar_dados(ARQ_BIN, total_registros);
    if (vendas == NULL) return NULL;

    printf("[Etapa 2] Insertion Sort em %d registros (pode demorar varios minutos)...\n",
           *total_registros);
    insertionSort(vendas, *total_registros);

    printf("[Etapa 2] Gravando %s...\n", ARQ_ORDENADO);
    if (Gravar_dados(ARQ_ORDENADO, vendas, *total_registros) != 0) {
        free(vendas);
        *total_registros = 0;
        return NULL;
    }

    printf("[Etapa 2] Arquivo ordenado gerado com sucesso!\n");
    return vendas;
}
