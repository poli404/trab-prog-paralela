#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ler_dados_csv.h"

#define MAX_LINHA 1024

/**
 * Função para alocar dinamicamente a estrutura de dados de uma ação.
 */
DadosAcao* alocar_dados_acao(const char *ticker, int diasTotais) {
    DadosAcao *acao = (DadosAcao*) malloc(sizeof(DadosAcao));
    if (!acao) {
        printf("Erro de alocacao de memoria para a acao.\n");
        exit(1);
    }
    
    strncpy(acao->ticker, ticker, sizeof(acao->ticker) - 1);
    acao->ticker[sizeof(acao->ticker) - 1] = '\0';
    acao->diasTotais = diasTotais;
    
    acao->precosAbertura = (double*) malloc(diasTotais * sizeof(double));
    acao->precosFechamento = (double*) malloc(diasTotais * sizeof(double));
    acao->precos_maximo = (double*) malloc(diasTotais * sizeof(double));
    acao->precos_minimo = (double*) malloc(diasTotais * sizeof(double));
    acao->variacaoDiaria = (double*) malloc(diasTotais * sizeof(double));
    acao->indiceMediaMovelSimples = (double*) malloc(diasTotais * sizeof(double));
    acao->rsi = (double*) malloc(diasTotais * sizeof(double));
    
    return acao;
}

/**
 * Função para liberar a memória alocada da ação.
 */
void liberar_dados_acao(DadosAcao *acao) {
    if (acao) {
        free(acao->precosAbertura);
        free(acao->precosFechamento);
        free(acao->precos_maximo);
        free(acao->precos_minimo);
        free(acao->variacaoDiaria);
        free(acao->indiceMediaMovelSimples);
        free(acao->rsi);
        free(acao);
    }
}

/**
 * Conta o número de linhas de dados válidas em um arquivo CSV do Yahoo Finance.
 */
int contar_dias_csv(const char *nome_arquivo) {
    FILE *arquivo = fopen(nome_arquivo, "r");
    if (!arquivo) {
        printf("Erro ao abrir o arquivo: %s\n", nome_arquivo);
        return -1;
    }

    char linha[MAX_LINHA];
    int contador = 0;

    // Ignora o cabeçalho
    if (fgets(linha, sizeof(linha), arquivo) == NULL) {
        fclose(arquivo);
        return 0;
    }

    while (fgets(linha, sizeof(linha), arquivo) != NULL) {
        if (strlen(linha) > 5) {
            contador++;
        }
    }

    fclose(arquivo);
    return contador;
}


int carregar_dados_csv(const char *nome_arquivo, DadosAcao *acao) {
    FILE *arquivo = fopen(nome_arquivo, "r");
    if (!arquivo) {
        printf("Erro ao abrir o arquivo CSV: %s\n", nome_arquivo);
        return 0;
    }

    char linha[MAX_LINHA];
    fgets(linha, sizeof(linha), arquivo); // Ignora o cabeçalho

    int i = 0;
    while (fgets(linha, sizeof(linha), arquivo) != NULL && i < acao->diasTotais) {
        char *token = strtok(linha, ","); // Date
        if (!token) continue;

        token = strtok(NULL, ","); // Open
        if (token) acao->precosAbertura[i] = atof(token);

        token = strtok(NULL, ","); // High
        if (token) acao->precos_maximo[i] = atof(token);

        token = strtok(NULL, ","); // Low
        if (token) acao->precos_minimo[i] = atof(token);

        token = strtok(NULL, ","); // Close
        if (token) acao->precosFechamento[i] = atof(token);

        i++;
    }

    fclose(arquivo);
    return 1;
}