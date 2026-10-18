#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "ler_dados_csv.h"

#define maxAcoes 7

const char *tickers[maxAcoes] = {
  "ABEV3 (Ambev)", "CEAB3 (C&A)", "ITUB4 (Itaú)", "PETR4 (Petrobras)", "VALE3 (Vale)", "VIVA3 (Vivara)", "WEGE3 (WEG)"
};

const char *arquivosCsv[maxAcoes] = {
  "dados_B3/ABEV3.csv",
  "dados_B3/CEAB3.csv",
  "dados_B3/ITUB4.csv",
  "dados_B3/PETR4.csv",
  "dados_B3/VALE3.csv",
  "dados_B3/VIVA3.csv",
  "dados_B3/WEGE3.csv"
};

void processaSequencial(DadosAcao *acao, int tamPeriodoIndices) {
    // 1. Variação percentual do fechamento em relação ao dia anterior
    acao->variacaoDiaria[0] = 0.0;
    for (int i = 1; i < acao->diasTotais; i++) {
        acao->variacaoDiaria[i] = (acao->precosFechamento[i] - acao->precosFechamento[i - 1]) / acao->precosFechamento[i - 1];
    }

    // 2. Média Móvel Simples (MMS)
    for (int i = 0; i < acao->diasTotais; i++) {
        if (i < tamPeriodoIndices - 1) {
            acao->indiceMediaMovelSimples[i] = 0.0;
        } else {
            double soma = 0.0;
            for (int j = 0; j < tamPeriodoIndices; j++) {
                soma += acao->precosFechamento[i - j];
            }
            acao->indiceMediaMovelSimples[i] = soma / tamPeriodoIndices;
        }
    }

    // 3. Índice de Força Relativa (RSI) simplificado
    for (int i = 0; i < acao->diasTotais; i++) {
        if (i < tamPeriodoIndices) {
            acao->rsi[i] = 50.0;
            continue;
        }
        double ganhoAcumulado = 0.0;
        double perdaAcumulada = 0.0;
        for (int j = 0; j < tamPeriodoIndices; j++) {
            double var = acao->variacaoDiaria[i - j];
            if (var > 0) ganhoAcumulado += var;
            else perdaAcumulada += -var;
        }
        if (perdaAcumulada == 0) {
            acao->rsi[i] = 100.0;
        } else {
            double rs = ganhoAcumulado / perdaAcumulada;
            acao->rsi[i] = 100.0 - (100.0 / (1.0 + rs));
        }
    }
}

int main() {

    int tamPeriodoIndices;
    char caminhoPasta[50] = "dados_B3/";
    char* arquivoAcao = (char*)malloc(100 * sizeof(char));  
    char extensaoCSV[5] = ".csv";  

    printf("=== APLICACAO SEQUENCIAL: PREVISOES FINANCEIRAS ===\nAções disponíveis:\n");
    for (int i = 0; i < maxAcoes; i++) {
        printf(" - %s\n", tickers[i]);
    }
    printf("Qual ação deseja processar? (Se quiser processar todas, digite 'todas'):");
    scanf("%s", arquivoAcao);

    printf("\nQual a janela do período de dias considerados no cálculo dos índices? ");
    scanf("%d", &tamPeriodoIndices);

    if (arquivoAcao == NULL || strlen(arquivoAcao) == 0) {
        printf("[ERRO] Nenhuma ação fornecida.\n");
        free(arquivoAcao);
        exit(1);
    }
    if (strcmp(arquivoAcao, "todas") == 0) {
        // Processar todas as ações
        clock_t inicioClock = clock();
        for (int i = 0; i < maxAcoes; i++) {
            int diasTotais = contaDiasAcao(arquivosCsv[i]);
            DadosAcao *acao = alocaMemoriaAcao(arquivosCsv[i], diasTotais);
            processaSequencial(acao, tamPeriodoIndices);
        }
        clock_t fimClock = clock();
        double tempo_gasto = (double)(fimClock - inicioClock) / CLOCKS_PER_SEC;

        printf("\nProcessamento dos arquivos concluído com sucesso!\n");
        printf("Tempo de execucao sequencial total: %.6f segundos\n", tempo_gasto);

        free(arquivoAcao);
        exit(0);
    } else {
        strcat(caminhoPasta, arquivoAcao);
        strcat(caminhoPasta, extensaoCSV);
        arquivoAcao = caminhoPasta;
    }

    // Contagem e carregamento utilizando o módulo separado
    int diasTotais = contaDiasAcao(arquivoAcao);
    if (diasTotais <= 0) {
        printf("[ERRO] Arquivo CSV vazio ou nao encontrado: %s\n", arquivoAcao);
        exit(1);
    }

    printf("Arquivo carregado: %s | Total de dias uteis: %d\n", arquivoAcao, diasTotais);

    DadosAcao *acao = alocaMemoriaAcao(arquivoAcao, diasTotais);
    if (!leArquivoCSV(arquivoAcao, acao)) {
        liberaMemoriaAcao(acao);
        exit(1);
    }

    clock_t inicioClock = clock();
    processaSequencial(acao, tamPeriodoIndices);
    clock_t fimClock = clock();
    
    double tempo_gasto = (double)(fimClock - inicioClock) / CLOCKS_PER_SEC;

    printf("\nProcessamento concluido com sucesso!\n");
    printf("Tempo de execucao sequencial: %.6f segundos\n", tempo_gasto);
    printf("\nAmostra dos ultimos 5 dias calculados:\n");
    printf("Dia\tFechamento\tVariacao\tMMS(%d)\t\tRSI(%d)\n", tamPeriodoIndices, tamPeriodoIndices);
    for (int i = diasTotais - 5; i < diasTotais; i++) {
        if (i >= 0) {
            printf("%d\t%.2f\t\t%.4f%%\t\t%.2f\t\t%.2f\n", 
                i, 
                acao->precosFechamento[i],
                acao->variacaoDiaria[i] * 100,
                acao->indiceMediaMovelSimples[i],
                acao->rsi[i]
            );
        }
    }

    liberaMemoriaAcao(acao);
    exit(0);
}
