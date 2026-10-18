#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <pthread.h>
#include "ler_dados_csv.h"

#define maxAcoes 7
#define maxThreads 7

typedef struct {
  const char *ticker, *arquivoCsv;
  DadosAcao *dados;
  int tid, periodo;
} tipoPack;

// dados utilizados pelas threads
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

pthread_mutex_t printMutex = PTHREAD_MUTEX_INITIALIZER;

// calcula os indicadores de todos os dias da acao atribuida a thread
void *processaParalelo(void *acao)
{
  tipoPack *pack;
  DadosAcao *dados;
  int periodo, dia, j, diaVariacao;
  double soma, ganhoAcumulado, perdaAcumulada, variacao, rs;

  pack = (tipoPack *)acao;
  dados = pack->dados;
  periodo = pack->periodo;

  for (dia = 0; dia < dados->diasTotais; dia++)
  {
    // variação diária do fechamento
    if (dia == 0)
    {
      dados->variacaoDiaria[dia] = 0.0;
    }
    else
    {
      dados->variacaoDiaria[dia] =
        (dados->precosFechamento[dia] - dados->precosFechamento[dia - 1]) /
        dados->precosFechamento[dia - 1];
    }

    // média móvel simples
    if (dia < periodo - 1)
    {
      dados->indiceMediaMovelSimples[dia] = 0.0;
    }
    else
    {
      soma = 0.0;
      for (j = 0; j < periodo; j++)
        soma += dados->precosFechamento[dia - j];
      dados->indiceMediaMovelSimples[dia] = soma / periodo;
    }

    // RSI
    if (dia < periodo)
    {
      dados->rsi[dia] = 50.0;
    }
    else
    {
      ganhoAcumulado = 0.0;
      perdaAcumulada = 0.0;
      for (j = 0; j < periodo; j++)
      {
        diaVariacao = dia - j;
        variacao =
          (dados->precosFechamento[diaVariacao] -
           dados->precosFechamento[diaVariacao - 1]) /
          dados->precosFechamento[diaVariacao - 1];
        if (variacao > 0.0)
          ganhoAcumulado += variacao;
        else
          perdaAcumulada += -variacao;
      }

      if (perdaAcumulada == 0.0)
      {
        dados->rsi[dia] = 100.0;
      }
      else
      {
        rs = ganhoAcumulado / perdaAcumulada;
        dados->rsi[dia] = 100.0 - (100.0 / (1.0 + rs));
      }
    }
  }

  pthread_mutex_lock(&printMutex);
  printf("[Thread %d] %s: %d dias calculados\n",
         pack->tid, pack->ticker, dados->diasTotais);
  pthread_mutex_unlock(&printMutex);

  return NULL;
}

// libera os dados carregados para cada acao
void liberaAcoes(tipoPack *acoes, int quantidade)
{
  int i;

  for (i = 0; i < quantidade; i++)
    liberaMemoriaAcao(acoes[i].dados);
}

int main()
{
  tipoPack acoes[maxAcoes] = {0};
  pthread_t threads[maxThreads];
  int indicesSelecionados[maxAcoes];
  int nAcoes, periodo, i, j, selecao, dias, erro, threadsCriadas, diaResultado, resultado;

  clock_t inicioClockParalelo, fimClockParalelo;
  double tempoParalelo;
  DadosAcao *dados;

  printf("=== APLICACAO PARALELA: PREVISOES FINANCEIRAS (PTHREADS) ===\n");
  printf("Quantas acoes deseja processar (1 a %d)? ", maxAcoes);
  if (scanf("%d", &nAcoes) != 1 || nAcoes < 1 || nAcoes > maxAcoes)
  {
    printf("[ERRO] Quantidade de acoes invalida.\n");
    exit(1);
  }

  if (nAcoes == maxAcoes)
  {
    for (i = 0; i < maxAcoes; i++)
    {
      indicesSelecionados[i] = i;
      acoes[i].ticker = tickers[indicesSelecionados[i]];
      acoes[i].arquivoCsv = arquivosCsv[indicesSelecionados[i]];
    }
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
      acoes[i].ticker = tickers[indicesSelecionados[i]];
      acoes[i].arquivoCsv = arquivosCsv[indicesSelecionados[i]];
    }
  }

  printf("Qual a janela do periodo de dias considerados nos calculos? ");
  if (scanf("%d", &periodo) != 1 || periodo < 1)
  {
    printf("[ERRO] Periodo invalido.\n");
    exit(1);
  }

  // carrega os dados antes de iniciar o processamento paralelo
  for (i = 0; i < nAcoes; i++)
  {
    dias = contaDiasAcao(acoes[i].arquivoCsv);
    if (dias <= 0)
    {
      printf("[ERRO] Nao foi possivel ler os dias de %s.\n",
              acoes[i].arquivoCsv);
      liberaAcoes(acoes, nAcoes);
      exit(1);
    }
    if (periodo > dias)
    {
      printf("[ERRO] O periodo (%d) excede os %d dias de %s.\n",
              periodo, dias, acoes[i].ticker);
      liberaAcoes(acoes, nAcoes);
      exit(1);
    }

    acoes[i].dados = alocaMemoriaAcao(acoes[i].ticker, dias);
    if (!leArquivoCSV(acoes[i].arquivoCsv, acoes[i].dados))
    {
      printf("[ERRO] Nao foi possivel carregar %s.\n", acoes[i].arquivoCsv);
      liberaAcoes(acoes, nAcoes);
      exit(1);
    }
  }

  // cria exatamente uma thread para cada acao
  for (i = 0; i < nAcoes; i++)
  {
    acoes[i].tid = i;
    acoes[i].periodo = periodo;
  }

  // inicia uma thread para calcular todos os dias de cada acao
  inicioClockParalelo = clock();
  threadsCriadas = 0;
  for (i = 0; i < nAcoes; i++)
  {
    erro = pthread_create(&threads[i], NULL, processaParalelo, (void *)&acoes[i]);
    if (erro != 0)
    {
      printf("[ERRO] Falha ao criar a thread %d (codigo %d).\n", i, erro);
      for (j = 0; j < threadsCriadas; j++)
        pthread_join(threads[j], NULL);
      liberaAcoes(acoes, nAcoes);
      exit(1);
    }
    threadsCriadas++;
  }

  // espera todas as threads acabarem
  for (i = 0; i < threadsCriadas; i++) {
    pthread_join(threads[i], NULL);
  }
  fimClockParalelo = clock();

  // mostra os resultados calculados
  for (i = 0; i < nAcoes; i++)
  {
    dados = acoes[i].dados;
    diaResultado = dados->diasTotais - 1;
    printf("\n%s (%d dias)\n", dados->ticker, dados->diasTotais);
    printf("Resultados no ultimo dia (indice %d): Variacao Diaria=%.4f, MMS=%.4f, RSI=%.4f\n",
           diaResultado, dados->variacaoDiaria[diaResultado],
           dados->indiceMediaMovelSimples[diaResultado],
           dados->rsi[diaResultado]);

    if (dados->rsi[diaResultado - acoes[i].periodo] < dados->rsi[diaResultado] || dados->rsi[diaResultado] > 70) {
        printf("[RECOMEDAÇÃO] Dados os indicadores técnicos calculados para o período considerado, é recomendada a COMPRA\n");
    } else if (dados->rsi[diaResultado - acoes[i].periodo] > dados->rsi[diaResultado] || dados->rsi[diaResultado] < 30) {
        printf("[RECOMEDAÇÃO] Dados os indicadores técnicos calculados para o período considerado, é recomendada a VENDA\n");
    } else {
        printf("[RECOMEDAÇÃO] Sem recomendações específicas.\n");
    }
  }

  tempoParalelo = (double)(fimClockParalelo - inicioClockParalelo) / CLOCKS_PER_SEC;
  printf("\nTempo total de execucao paralela: %.6f segundos\n", tempoParalelo);
  liberaAcoes(acoes, nAcoes);
  pthread_mutex_destroy(&printMutex);

  exit(0);
}
