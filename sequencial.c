#include <stdio.h>
#include <stdlib.h>
#include <time.h>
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
    int indicesSelecionados[maxAcoes];
    int nAcoes, tamPeriodoIndices, i, j, selecao, diasTotais, diaResultado;
    clock_t inicioClock, fimClock;
    double tempo_gasto;
    DadosAcao *acao;

    printf("=== APLICACAO SEQUENCIAL: PREVISOES FINANCEIRAS ===\n");
    printf("Quantas acoes deseja processar (1 a %d)? ", maxAcoes);
    if (scanf("%d", &nAcoes) != 1 || nAcoes < 1 || nAcoes > maxAcoes)
    {
        printf("[ERRO] Quantidade de acoes invalida.\n");
        exit(1);
    }

    if (nAcoes == maxAcoes)
    {
        for (i = 0; i < maxAcoes; i++)
            indicesSelecionados[i] = i;
    }
    else
    {
        printf("Selecione as acoes a serem processadas:\n");
        for (i = 0; i < maxAcoes; i++)
            printf("  %d - %s\n", i + 1, tickers[i]);

        for (i = 0; i < nAcoes; i++)
        {
            printf("Selecione a acao %d (1 a %d): ", i + 1, maxAcoes);
            if (scanf("%d", &selecao) != 1 || selecao < 1 || selecao > maxAcoes)
            {
                printf("[ERRO] Selecao de acao invalida.\n");
                exit(1);
            }

            indicesSelecionados[i] = selecao - 1;
            for (j = 0; j < i; j++)
            {
                if (indicesSelecionados[j] == indicesSelecionados[i])
                {
                    printf("[ERRO] A mesma acao nao pode ser selecionada mais de uma vez.\n");
                    exit(1);
                }
            }
        }
    }

    printf("Qual a janela do periodo de dias considerados nos calculos? ");
    if (scanf("%d", &tamPeriodoIndices) != 1 || tamPeriodoIndices < 1)
    {
        printf("[ERRO] Periodo invalido.\n");
        exit(1);
    }

    inicioClock = clock();
    for (i = 0; i < nAcoes; i++)
    {
        selecao = indicesSelecionados[i];
        diasTotais = contaDiasAcao(arquivosCsv[selecao]);
        if (diasTotais <= 0)
        {
            printf("[ERRO] Arquivo vazio ou nao encontrado: %s\n",
                   arquivosCsv[selecao]);
            exit(1);
        }
        if (tamPeriodoIndices > diasTotais)
        {
            printf("[ERRO] O periodo (%d) excede os %d dias de %s.\n",
                   tamPeriodoIndices, diasTotais, tickers[selecao]);
            exit(1);
        }

        acao = alocaMemoriaAcao(tickers[selecao], diasTotais);
        if (!leArquivoCSV(arquivosCsv[selecao], acao))
        {
            printf("[ERRO] Nao foi possivel carregar %s.\n", arquivosCsv[selecao]);
            liberaMemoriaAcao(acao);
            exit(1);
        }

        processaSequencial(acao, tamPeriodoIndices);
        diaResultado = diasTotais - 1;
        printf("\nAção %s:\nResultados no ultimo dia: Variacao Diaria=%.4f, MMS=%.4f, RSI=%.4f\n",
               acao->ticker, acao->variacaoDiaria[diaResultado],
               acao->indiceMediaMovelSimples[diaResultado], acao->rsi[diaResultado]);
        mostraRecomendacao(acao, tamPeriodoIndices);
        liberaMemoriaAcao(acao);
    }

    fimClock = clock();
    tempo_gasto = (double)(fimClock - inicioClock) / CLOCKS_PER_SEC;
    printf("\nProcessamento dos arquivos concluido com sucesso!\n");
    printf("Tempo de execucao sequencial: %.6f segundos\n", tempo_gasto);
    return 0;
}
