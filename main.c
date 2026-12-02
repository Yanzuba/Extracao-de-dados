#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "vendas.h"
#include "indice.h"
#include "desempenho.h"

/* ------------------------------------------------------------------ */
/* Leitura do teclado                                                  */
/* ------------------------------------------------------------------ */

/* Pergunta s/n. Apertar so ENTER conta como NAO. */
static int perguntar_sim_nao(const char *pergunta)
{
    char resp[16];

    printf("%s [s/N]: ", pergunta);
    fflush(stdout);
    if (fgets(resp, sizeof(resp), stdin) == NULL) return 0;
    return (resp[0] == 's' || resp[0] == 'S');
}

/* Le um numero inteiro. Retorna 1 se leu, 0 se a entrada era invalida,
   -1 se o teclado fechou (EOF). */
static int ler_numero(const char *texto, long *valor)
{
    char linha[64];
    char *fim;

    printf("%s", texto);
    fflush(stdout);
    if (fgets(linha, sizeof(linha), stdin) == NULL) return -1;

    *valor = strtol(linha, &fim, 10);
    return (fim != linha) ? 1 : 0;
}

/* ------------------------------------------------------------------ */
/* Funcoes de apoio                                                    */
/* ------------------------------------------------------------------ */

/* Confere se TODO registro do vetor e encontrado pelo indice, e se a
   posicao/quantidade guardadas realmente cobrem aquele registro. */
static int conferir_indice(const Indice *idx, const Dados *vet, int total)
{
    for (int i = 0; i < total; i++) {
        EntradaIndice e;
        if (!Indice_buscar(idx, vet[i].User_ID, &e, NULL)) return 0;
        if (i < e.posicao || i >= e.posicao + e.quantidade) return 0;
        if (vet[e.posicao].User_ID != vet[i].User_ID) return 0;
    }
    return 1;
}

static void liberar_indice(Indice **idx)
{
    if (*idx != NULL) {
        Indice_liberar(*idx);
        *idx = NULL;
    }
}

/* ------------------------------------------------------------------ */
/* Opcoes do menu                                                      */
/* ------------------------------------------------------------------ */

/* 1 - Etapas 1 e 2. A ordenacao (Insertion Sort) e opcional quando o
   arquivo ordenado ja existe. */
static void opcao_carregar(Dados **vendas, int *total, Indice **idx, int *tem_resultados)
{
    int regerar;
    Dados *novo = NULL;
    int novo_total = 0;

    if (Arquivo_existe(ARQ_ORDENADO)) {
        printf("\nO arquivo ordenado %s ja existe.\n", ARQ_ORDENADO);
        printf("Regerar com Insertion Sort pode levar varios minutos.\n");
        regerar = perguntar_sim_nao("Deseja regerar o arquivo ordenado?");
    } else {
        printf("\nO arquivo ordenado %s nao existe, ele sera gerado agora.\n", ARQ_ORDENADO);
        printf("Isso usa o Insertion Sort e pode levar varios minutos.\n");
        regerar = 1;
    }
    printf("\n");

    if (regerar) {
        novo = Gerar_arquivo_ordenado(ARQ_CSV, &novo_total);
    } else {
        printf("Pulando a ordenacao. Carregando %s...\n", ARQ_ORDENADO);
        novo = Carregar_dados(ARQ_ORDENADO, &novo_total);
        if (novo != NULL && !Esta_ordenado(novo, novo_total)) {
            printf("ERRO: %s nao esta ordenado por User_ID.\n", ARQ_ORDENADO);
            printf("Escolha a opcao 1 de novo e responda 's' para regerar o arquivo.\n");
            free(novo);
            novo = NULL;
        }
    }

    if (novo == NULL) {
        printf("Nao foi possivel preparar a base de dados.\n");
        return;
    }

    /* Dados novos: o indice e os resultados antigos deixam de valer */
    free(*vendas);
    *vendas = novo;
    *total = novo_total;
    liberar_indice(idx);
    *tem_resultados = 0;

    printf("\n%d registros ordenados por User_ID prontos na memoria.\n", *total);
}

/* 2 - Etapa 3 */
static void opcao_construir_indice(const Dados *vendas, int total, Indice **idx, int *tem_resultados)
{
    if (vendas == NULL) {
        printf("\nCarregue os dados primeiro (opcao 1).\n");
        return;
    }

    liberar_indice(idx);
    *tem_resultados = 0;

    printf("\n[Etapa 3] Construindo o indice...\n");
    clock_t t0 = clock();
    *idx = Construir_indice(vendas, total);
    double ms = 1000.0 * (double)(clock() - t0) / (double)CLOCKS_PER_SEC;

    if (*idx == NULL) return;

    Indice_imprimir_info(*idx);
    printf("Indice construido em %.1f ms.\n", ms);
    printf("Conferindo o indice contra todos os registros... %s\n",
           conferir_indice(*idx, vendas, total) ? "OK" : "FALHOU!");
}

/* 3 - Etapa 4 (e mostra a tabela da etapa 5 no final) */
static void opcao_testes(const Dados *vendas, int total, const Indice *idx,
                         Resultado res[NUM_TESTES], int *tem_resultados)
{
    if (vendas == NULL) {
        printf("\nCarregue os dados primeiro (opcao 1).\n");
        return;
    }
    if (idx == NULL) {
        printf("\nConstrua o indice primeiro (opcao 2).\n");
        return;
    }

    printf("\n[Etapa 4] Bateria de testes: %d chaves aleatorias e %d sequenciais\n\n",
           NUM_CHAVES, NUM_CHAVES);

    if (Executar_testes(vendas, total, idx, res) != 0) {
        printf("Falha ao executar os testes.\n");
        return;
    }

    *tem_resultados = 1;
    printf("\n");
    Exibir_tabela(res);
}

/* 4 - Tabela comparativa */
static void opcao_tabela(const Resultado res[NUM_TESTES], int tem_resultados)
{
    if (!tem_resultados) {
        printf("\nAinda nao ha resultados. Execute a bateria de testes (opcao 3).\n");
        return;
    }
    printf("\n");
    Exibir_tabela(res);
}

/* 5 - Busca de um User_ID qualquer pelos dois metodos */
static void opcao_buscar_unico(const Dados *vendas, int total, const Indice *idx)
{
    long chave;

    if (vendas == NULL) {
        printf("\nCarregue os dados primeiro (opcao 1).\n");
        return;
    }
    if (idx == NULL) {
        printf("\nConstrua o indice primeiro (opcao 2).\n");
        return;
    }

    if (ler_numero("\nDigite o User_ID a buscar: ", &chave) != 1) {
        printf("Valor invalido.\n");
        return;
    }

    long long comp_indice = 0, comp_binaria = 0;
    EntradaIndice e;
    int achou_indice = Indice_buscar(idx, chave, &e, &comp_indice);
    int pos_binaria = Busca_binaria(vendas, total, chave, &comp_binaria);

    printf("\nEstrutura de Indice (%s): ", Indice_nome());
    if (achou_indice)
        printf("achou na posicao %ld (%d registro(s) seguidos), %lld comparacoes\n",
               e.posicao, e.quantidade, comp_indice);
    else
        printf("nao achou (%lld comparacoes)\n", comp_indice);

    printf("Pesquisa Binaria: ");
    if (pos_binaria >= 0)
        printf("achou na posicao %d, %lld comparacoes\n", pos_binaria, comp_binaria);
    else
        printf("nao achou (%lld comparacoes)\n", comp_binaria);

    /* Vai direto ao registro no arquivo binario usando a posicao do indice */
    if (achou_indice) {
        FILE *arq = fopen(ARQ_ORDENADO, "rb");
        Dados r;
        if (arq != NULL && Ler_registro(arq, e.posicao, &r) == 0) {
            printf("\nPrimeiro registro desse User_ID, lido do arquivo %s:\n", ARQ_ORDENADO);
            printf("  User_ID=%ld Product_ID=%s Gender=%c Age=%s Occupation=%d Purchase=%d\n",
                   r.User_ID, r.Product_ID, r.Gender, r.Age, r.Occupation, r.Purchase);
        }
        if (arq != NULL) fclose(arq);
    }
}

/* ------------------------------------------------------------------ */
/* Menu                                                                */
/* ------------------------------------------------------------------ */

static void exibir_menu(const Dados *vendas, int total, const Indice *idx, int tem_resultados)
{
    printf("\n==================== MENU ====================\n");

    if (vendas != NULL) printf(" Dados  : carregados (%d registros)\n", total);
    else                printf(" Dados  : nao carregados\n");

    if (idx != NULL)    printf(" Indice : construido (%s)\n", Indice_nome());
    else                printf(" Indice : nao construido\n");

    printf(" Testes : %s\n", tem_resultados ? "executados" : "nao executados");
    printf("----------------------------------------------\n");
    printf(" 1 - Carregar dados (arquivo ordenado)\n");
    printf(" 2 - Construir o indice\n");
    printf(" 3 - Executar a bateria de testes (100 aleatorias + 100 sequenciais)\n");
    printf(" 4 - Exibir a tabela comparativa\n");
    printf(" 5 - Buscar um User_ID (indice x pesquisa binaria)\n");
    printf(" 0 - Sair\n");
    printf("==============================================\n");
}

int main(void)
{
    Dados *vendas = NULL;
    int total = 0;
    Indice *idx = NULL;
    Resultado res[NUM_TESTES];
    int tem_resultados = 0;
    long opcao = -1;

    do {
        exibir_menu(vendas, total, idx, tem_resultados);

        int lido = ler_numero("Escolha uma opcao: ", &opcao);
        if (lido < 0) break;                 /* teclado fechado: sai */
        if (lido == 0) opcao = -1;

        switch (opcao) {
            case 1: opcao_carregar(&vendas, &total, &idx, &tem_resultados); break;
            case 2: opcao_construir_indice(vendas, total, &idx, &tem_resultados); break;
            case 3: opcao_testes(vendas, total, idx, res, &tem_resultados); break;
            case 4: opcao_tabela(res, tem_resultados); break;
            case 5: opcao_buscar_unico(vendas, total, idx); break;
            case 0: break;
            default: printf("\nOpcao invalida.\n"); break;
        }
    } while (opcao != 0);

    /* Libera tudo so no final, quando nao vamos mais usar */
    liberar_indice(&idx);
    free(vendas);
    printf("\nMemoria liberada. Fim do programa!\n");
    return 0;
}
