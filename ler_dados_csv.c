#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include "ler_dados_csv.h"

#define maxLinhas 1024

static int linhaDatada(const char *linha) {
    return strlen(linha) >= 10 &&
           isdigit((unsigned char)linha[0]) &&
           isdigit((unsigned char)linha[1]) &&
           isdigit((unsigned char)linha[2]) &&
           isdigit((unsigned char)linha[3]) &&
           linha[4] == '-' &&
           isdigit((unsigned char)linha[5]) &&
           isdigit((unsigned char)linha[6]) &&
           linha[7] == '-' &&
           isdigit((unsigned char)linha[8]) &&
           isdigit((unsigned char)linha[9]);
}

DadosAcao* alocaMemoriaAcao(const char *ticker, int diasTotais) {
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
    acao->precoMaximo = (double*) malloc(diasTotais * sizeof(double));
    acao->precoMinimo = (double*) malloc(diasTotais * sizeof(double));
    acao->variacaoDiaria = (double*) malloc(diasTotais * sizeof(double));
    acao->indiceMediaMovelSimples = (double*) malloc(diasTotais * sizeof(double));
    acao->rsi = (double*) malloc(diasTotais * sizeof(double));
    
    return acao;
}

/**
 * Função para liberar a memória alocada da ação.
 */
void liberaMemoriaAcao(DadosAcao *acao) {
    if (acao) {
        free(acao->precosAbertura);
        free(acao->precosFechamento);
        free(acao->precoMaximo);
        free(acao->precoMinimo);
        free(acao->variacaoDiaria);
        free(acao->indiceMediaMovelSimples);
        free(acao->rsi);
        free(acao);
    }
}

/**
 * Conta o número de linhas de dados válidas em um arquivo CSV do Yahoo Finance.
 */
int contaDiasAcao(const char *arquivo) {
    FILE *fp = fopen(arquivo, "r");
    if (!fp) {
        printf("Erro ao abrir o arquivo: %s\n", arquivo);
        return -1;
    }

    char linha[maxLinhas];
    int contador = 0;

    while (fgets(linha, sizeof(linha), fp) != NULL) {
        if (linhaDatada(linha)) {
            contador++;
        }
    }

    fclose(fp);
    return contador;
}


int leArquivoCSV(const char *arquivo, DadosAcao *acao) {
    FILE *fp = fopen(arquivo, "r");
    if (!fp) {
        printf("Erro ao abrir o arquivo CSV: %s\n", arquivo);
        return 0;
    }

    char linha[maxLinhas];
    int indiceAbertura = 1;
    int indiceMaximo = 2;
    int indiceMinimo = 3;
    int indiceFechamento = 4;

    if (fgets(linha, sizeof(linha), fp) == NULL) {
        fclose(fp);
        return 0;
    }

    const char *cabecalhoMultiIndice = "Price,Close,High,Low,Open,Volume";
    if (strncmp(linha, cabecalhoMultiIndice, strlen(cabecalhoMultiIndice)) == 0) {
        indiceAbertura = 4;
        indiceFechamento = 1;
    }

    int i = 0;
    while (fgets(linha, sizeof(linha), fp) != NULL && i < acao->diasTotais) {
        if (!linhaDatada(linha)) {
            continue;
        }

        char *campos[8] = {0};
        int quantidadeCampos = 0;
        char *token = strtok(linha, ",");
        while (token != NULL && quantidadeCampos < 8) {
            campos[quantidadeCampos++] = token;
            token = strtok(NULL, ",");
        }

        int maiorIndice = indiceAbertura;
        if (indiceMaximo > maiorIndice) maiorIndice = indiceMaximo;
        if (indiceMinimo > maiorIndice) maiorIndice = indiceMinimo;
        if (indiceFechamento > maiorIndice) maiorIndice = indiceFechamento;
        if (quantidadeCampos <= maiorIndice) {
            continue;
        }

        acao->precosAbertura[i] = atof(campos[indiceAbertura]);
        acao->precoMaximo[i] = atof(campos[indiceMaximo]);
        acao->precoMinimo[i] = atof(campos[indiceMinimo]);
        acao->precosFechamento[i] = atof(campos[indiceFechamento]);
        i++;
    }

    fclose(fp);
    return i == acao->diasTotais;
}