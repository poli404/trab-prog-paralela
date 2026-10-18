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

void processaSequencial(DadosAcao *acao, int tamPeriodoIndices)
{
    int i, j, dia, diaVariacao;
    double soma, ganhoAcumulado, perdaAcumulada, variacao, rs;

    // variacao diaria
    acao->variacaoDiaria[0] = 0.0;
    for (i = 1; i < acao->diasTotais; i++) {
        acao->variacaoDiaria[i] = (acao->precosFechamento[i] - acao->precosFechamento[i - 1]) / acao->precosFechamento[i - 1];
    }

    // media movel simples
    for (i = 0; i < acao->diasTotais; i++) {
        if (i < tamPeriodoIndices - 1) {
            acao->indiceMediaMovelSimples[i] = 0.0;
        } else {
            soma = 0.0;
            for (j = 0; j < tamPeriodoIndices; j++) {
                soma += acao->precosFechamento[i - j];
            }
            acao->indiceMediaMovelSimples[i] = soma / tamPeriodoIndices;
        }
    }

    //rsi
    for (dia = 0; dia < acao->diasTotais; dia++) {
        if (dia < tamPeriodoIndices)
        {
            acao->rsi[dia] = 50.0;
        }
        else
        {
        ganhoAcumulado = 0.0;
        perdaAcumulada = 0.0;
        for (j = 0; j < tamPeriodoIndices; j++)
        {
            diaVariacao = dia - j;
            variacao =
            (acao->precosFechamento[diaVariacao] -
            acao->precosFechamento[diaVariacao - 1]) /
            acao->precosFechamento[diaVariacao - 1];
            if (variacao > 0.0)
                ganhoAcumulado += variacao;
            else
                perdaAcumulada += -variacao;
        }

        if (perdaAcumulada == 0.0)
        {
            acao->rsi[dia] = 100.0;
        }
        else
        {
            rs = ganhoAcumulado / perdaAcumulada;
            acao->rsi[dia] = 100.0 - (100.0 / (1.0 + rs));
        }
        }
    }
}

// define a recomendacao da aplicacao para os indices calculados
void mostraRecomendacao(DadosAcao *acao, int periodo)
{
    int diaAtual, diaComparacao;

    diaAtual = acao->diasTotais - 1;
    diaComparacao = diaAtual - periodo;
    if (diaComparacao < 0)
        diaComparacao = 0;

    if (acao->rsi[diaAtual] > acao->rsi[diaComparacao] || acao->rsi[diaAtual] > 70)
    {
        printf("[RECOMENDACAO] Dados os indicadores tecnicos calculados para o periodo considerado, e recomendada a COMPRA\n");
    }
    else if (acao->rsi[diaAtual] < acao->rsi[diaComparacao] || acao->rsi[diaAtual] < 30)
    {
        printf("[RECOMENDACAO] Dados os indicadores tecnicos calculados para o periodo considerado, e recomendada a VENDA\n");
    }
    else
    {
        printf("[RECOMENDACAO] Sem recomendacoes especificas.\n");
    }
}

int main()
{
    int tamPeriodoIndices;
    int i, diasTotais;
    clock_t inicioClock, fimClock;
    double tempo_gasto;
    DadosAcao *acao;
    char caminhoPasta[50] = "dados_B3/";
    char* arquivoAcao = (char*)malloc(100 * sizeof(char));  
    char extensaoCSV[5] = ".csv";  

    printf("=== APLICACAO SEQUENCIAL: PREVISOES FINANCEIRAS ===\nAções disponíveis:\n");
    for (i = 0; i < maxAcoes; i++) {
        printf(" - %s\n", tickers[i]);
    }
    printf("Qual ação deseja processar? (Se quiser processar todas, digite 'todas'):");
    scanf("%s", arquivoAcao);

    printf("\nQual a janela do período de dias considerados no cálculo dos índices? ");
    if (scanf("%d", &tamPeriodoIndices) != 1 || tamPeriodoIndices < 1) {
        printf("[ERRO] Periodo invalido.\n");
        free(arquivoAcao);
        exit(1);
    }

    if (arquivoAcao == NULL || strlen(arquivoAcao) == 0) {
        printf("[ERRO] Nenhuma ação fornecida.\n");
        free(arquivoAcao);
        exit(1);
    }
    if (strcmp(arquivoAcao, "todas") == 0) {
        // Processar todas as ações
        inicioClock = clock();
        for (i = 0; i < maxAcoes; i++) {
            diasTotais = contaDiasAcao(arquivosCsv[i]);
            if (diasTotais <= 0) {
                printf("[ERRO] Arquivo vazio ou nao encontrado: %s\n", arquivosCsv[i]);
                free(arquivoAcao);
                exit(1);
            }
            if (tamPeriodoIndices > diasTotais) {
                printf("[ERRO] O periodo (%d) excede os %d dias de %s.\n",
                       tamPeriodoIndices, diasTotais, tickers[i]);
                free(arquivoAcao);
                exit(1);
            }

            acao = alocaMemoriaAcao(tickers[i], diasTotais);
            if (!leArquivoCSV(arquivosCsv[i], acao)) {
                printf("[ERRO] Nao foi possivel carregar %s.\n", arquivosCsv[i]);
                liberaMemoriaAcao(acao);
                free(arquivoAcao);
                exit(1);
            }
            processaSequencial(acao, tamPeriodoIndices);
            printf("\nAção %s:\nResultados no ultimo dia: Variacao Diaria=%.4f, MMS=%.4f, RSI=%.4f\n", acao->ticker, acao->variacaoDiaria[diasTotais - 1], acao->indiceMediaMovelSimples[diasTotais - 1], acao->rsi[diasTotais - 1]);
            mostraRecomendacao(acao, tamPeriodoIndices);
            liberaMemoriaAcao(acao);
        }
        fimClock = clock();
        tempo_gasto = (double)(fimClock - inicioClock) / CLOCKS_PER_SEC;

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
    diasTotais = contaDiasAcao(arquivoAcao);
    if (diasTotais <= 0) {
        printf("[ERRO] Arquivo CSV vazio ou nao encontrado: %s\n", arquivoAcao);
        exit(1);
    }
    if (tamPeriodoIndices > diasTotais) {
        printf("[ERRO] O periodo (%d) excede os %d dias disponiveis.\n",
               tamPeriodoIndices, diasTotais);
        exit(1);
    }

    printf("Arquivo carregado: %s | Total de dias uteis: %d\n", arquivoAcao, diasTotais);

    acao = alocaMemoriaAcao(arquivoAcao, diasTotais);
    if (!leArquivoCSV(arquivoAcao, acao)) {
        liberaMemoriaAcao(acao);
        exit(1);
    }

    inicioClock = clock();
    processaSequencial(acao, tamPeriodoIndices);
    fimClock = clock();
    
    tempo_gasto = (double)(fimClock - inicioClock) / CLOCKS_PER_SEC;

    printf("\nProcessamento concluido com sucesso!\n");
    printf("Tempo de execucao sequencial: %.6f segundos\n", tempo_gasto);
    printf("\nAmostra dos ultimos 5 dias calculados:\n");
    printf("Dia\tFechamento\tVariacao\tMMS(%d)\t\tRSI(%d)\n", tamPeriodoIndices, tamPeriodoIndices);
    for (i = diasTotais - 5; i < diasTotais; i++) {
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

    mostraRecomendacao(acao, tamPeriodoIndices);
    liberaMemoriaAcao(acao);
    exit(0);
}
