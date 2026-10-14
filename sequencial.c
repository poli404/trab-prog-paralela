#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include "ler_dados_csv.h"

void processar_sequencial(DadosAcao *acao, int tamPeriodoIndices) {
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
    char caminho_pasta[50] = "dados_B3/";
    char* arquivoAcao = (char*)malloc(100 * sizeof(char));  
    char extensao_arq[5] = ".csv";  

    printf("=== APLICACAO SEQUENCIAL: PREVISOES FINANCEIRAS ===\n");
    printf("Qual ação deseja processar? ");
    scanf("%s", arquivoAcao);
    printf("\nQual a janela do período de dias considerados no cálculo dos índices? ");
    scanf("%d", &tamPeriodoIndices);

    strcat(caminho_pasta, arquivoAcao);
    strcat(caminho_pasta, extensao_arq);
    arquivoAcao = caminho_pasta;

    // Contagem e carregamento utilizando o módulo separado
    int diasTotais = contar_dias_csv(arquivoAcao);
    if (diasTotais <= 0) {
        printf("Erro: Arquivo CSV vazio ou nao encontrado: %s\n", arquivoAcao);
        return 1;
    }

    printf("Arquivo carregado: %s | Total de dias uteis: %d\n", arquivoAcao, diasTotais);

    DadosAcao *acao = alocar_dados_acao(arquivoAcao, diasTotais);
    if (!carregar_dados_csv(arquivoAcao, acao)) {
        liberar_dados_acao(acao);
        return 1;
    }

    clock_t inicioClock = clock();
    processar_sequencial(acao, tamPeriodoIndices);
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

    liberar_dados_acao(acao);
    return 0;
}
