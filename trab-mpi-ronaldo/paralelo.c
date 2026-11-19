/* 
Compilar: mpicc ler_dados_csv.c paralelo.c -o paralelo
Realizar o processamento paralelo: mpirun -np <numero de processos> paralelo
*/
#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>
#include "ler_dados_csv.h"

#define maxAcoes 7
#define tag 1

typedef struct {
  double variacaoDiaria;
  double mediaMovel;
  double rsiAtual;
  double rsiComparacao;
} tipoAcao;

typedef const char** tipoLista;

const char *tickers[maxAcoes] = {
  "ABEV3 (Ambev)", "ITUB4 (Itaú)", "PETR4 (Petrobras)", "VALE3 (Vale)", "WEGE3 (WEG)", "VIVA3 (Vivara)", "CEAB3 (C&A)"
};

const char *arquivosCsvB3[maxAcoes] = {
  "dados_B3/ABEV3.csv",
  "dados_B3/ITUB4.csv",
  "dados_B3/PETR4.csv",
  "dados_B3/VALE3.csv",
  "dados_B3/WEGE3.csv",
  "dados_B3/VIVA3.csv",
  "dados_B3/CEAB3.csv",
};

const char *arquivosCsvTeste05[5] = {
  "teste_2005/ABEV3.csv",
  "teste_2005/ITUB4.csv",
  "teste_2005/PETR4.csv",
  "teste_2005/VALE3.csv",
  "teste_2005/WEGE3.csv",
};

const char *arquivosCsvTeste10[5] = {
  "teste_2010/ABEV3.csv",
  "teste_2010/ITUB4.csv",
  "teste_2010/PETR4.csv",
  "teste_2010/VALE3.csv",
  "teste_2010/WEGE3.csv",
};

const char *arquivosCsvTeste15[5] = {
  "teste_2015/ABEV3.csv",
  "teste_2015/ITUB4.csv",
  "teste_2015/PETR4.csv",
  "teste_2015/VALE3.csv",
  "teste_2015/WEGE3.csv",
};

const char *arquivosCsvTeste20[maxAcoes] = {
  "teste_2020/ABEV3.csv",
  "teste_2020/ITUB4.csv",
  "teste_2020/PETR4.csv",
  "teste_2020/VALE3.csv",
  "teste_2020/WEGE3.csv",
  "teste_2020/VIVA3.csv",
  "teste_2020/CEAB3.csv",
};

const tipoLista arquivos[5] = {arquivosCsvB3, arquivosCsvTeste05, arquivosCsvTeste10, arquivosCsvTeste15, arquivosCsvTeste20};
const char **arquivo;

static int processaAcao(int indiceAcao, int periodo, tipoAcao *resultado, const char **arquivo)
{
  DadosAcao *dados;
  int dias, dia, j, diaVariacao, diaComparacao;
  double soma, ganhoAcumulado, perdaAcumulada, variacao, rs;

  dias = contaDiasAcao(arquivo[indiceAcao]);
  if (dias <= 0 || periodo > dias)
    return 0;

  dados = alocaMemoriaAcao(tickers[indiceAcao], dias);
  if (!leArquivoCSV(arquivo[indiceAcao], dados)) {
    liberaMemoriaAcao(dados);
    return 0;
  }

  for (dia = 0; dia < dados->diasTotais; dia++) {
    if (dia == 0)
      dados->variacaoDiaria[dia] = 0.0;
    else
      dados->variacaoDiaria[dia] =
        (dados->precosFechamento[dia] - dados->precosFechamento[dia - 1]) /
        dados->precosFechamento[dia - 1];

    if (dia < periodo - 1) {
      dados->indiceMediaMovelSimples[dia] = 0.0;
    } else {
      soma = 0.0;
      for (j = 0; j < periodo; j++)
        soma += dados->precosFechamento[dia - j];
      dados->indiceMediaMovelSimples[dia] = soma / periodo;
    }

    if (dia < periodo) {
      dados->rsi[dia] = 50.0;
    } else {
      ganhoAcumulado = 0.0;
      perdaAcumulada = 0.0;
      for (j = 0; j < periodo; j++) {
        diaVariacao = dia - j;
        variacao =
          (dados->precosFechamento[diaVariacao] - dados->precosFechamento[diaVariacao - 1]) / dados->precosFechamento[diaVariacao - 1];
        if (variacao > 0.0)
          ganhoAcumulado += variacao;
        else
          perdaAcumulada += -variacao;
      }

      if (perdaAcumulada == 0.0) {
        dados->rsi[dia] = 100.0;
      } else {
        rs = ganhoAcumulado / perdaAcumulada;
        dados->rsi[dia] = 100.0 - (100.0 / (1.0 + rs));
      }
    }
  }

  dia = dados->diasTotais - 1;
  diaComparacao = dia - periodo;
  if (diaComparacao < 0) {
    diaComparacao = 0;
  }

  resultado->variacaoDiaria = dados->variacaoDiaria[dia];
  resultado->mediaMovel = dados->indiceMediaMovelSimples[dia];
  resultado->rsiAtual = dados->rsi[dia];
  resultado->rsiComparacao = dados->rsi[diaComparacao];
  liberaMemoriaAcao(dados);
  return 1;
}

static void mostraRecomendacao(const tipoAcao *resultado)
{
  if (resultado->rsiAtual > resultado->rsiComparacao ||
      resultado->rsiAtual > 70.0) {
    printf("Dados os indicadores tecnicos calculados para o periodo considerado, é recomendada a COMPRA\n");
  } else if (resultado->rsiAtual < resultado->rsiComparacao ||
             resultado->rsiAtual < 30.0) {
    printf("Dados os indicadores tecnicos calculados para o periodo considerado, é recomendada a VENDA\n");
  } else {
    printf("Sem recomendacoes específicas.\n");
  }
}

static void verificaCorretude(const tipoAcao *resultadoParalelo, const tipoAcao *resultadoSequencial, int nAcoes) 
{
  printf("\n === TESTE DE CORRETUDE === \n");
  int i;
  for(i=0; i<nAcoes; i++){
    if ((resultadoParalelo[i].variacaoDiaria != resultadoSequencial[i].variacaoDiaria) ||
        (resultadoParalelo[i].mediaMovel != resultadoSequencial[i].mediaMovel) ||
        (resultadoParalelo[i].rsiAtual != resultadoSequencial[i].rsiAtual) ||
        (resultadoParalelo[i].rsiComparacao  != resultadoSequencial[i].rsiComparacao)) {
      printf("[FALHOU] Acao: %d: ; resultados finais divergem\n", i+1);
    } else {
      printf("[PASSOU] Acao: %d ; resultados finais conferem\n", i+1);
    }
  }
}

int main(int argc, char **argv)
{
  int id, np, nAcoes, periodo, i, j, indice, selecao, ret, indiceResultado, idArquivo, testes, teste;
  int indicesSelecionados[maxAcoes];
  double dadosResultado[4];
  tipoAcao resultados[maxAcoes], resultadosSequencial[maxAcoes];
  double inicioClockParalelo, tempoParalelo=0.0, inicioClockSeq, tempoSeq;

  MPI_Status st;
  MPI_Init(&argc, &argv);
  MPI_Comm_rank(MPI_COMM_WORLD, &id);
  MPI_Comm_size(MPI_COMM_WORLD, &np);

  if (id != 0) { // processos operários 
    MPI_Recv(&nAcoes, 1, MPI_INT, 0, tag, MPI_COMM_WORLD, &st);

    if (nAcoes == 0) // se o processo não recebeu ações (mais processos do que ações)
    {
      return 0; // ele não faz nada
    }

    MPI_Recv(&periodo, 1, MPI_INT, 0, tag, MPI_COMM_WORLD, &st);
    MPI_Recv(&idArquivo, 1, MPI_INT, 0, tag, MPI_COMM_WORLD, &st);
    MPI_Recv(indicesSelecionados, nAcoes, MPI_INT, 0, tag, MPI_COMM_WORLD, &st);
    
    if (idArquivo == 0)
      arquivo = arquivosCsvB3;
    else if (idArquivo >= 1 && idArquivo <= 4) // é um teste selecionado
      arquivo = arquivos[idArquivo];

    for (i = id - 1; i < nAcoes; i += np - 1) {
      indice = indicesSelecionados[i];
      tipoAcao resultado;
      ret = processaAcao(indice, periodo, &resultado, arquivo);
      dadosResultado[0] = resultado.variacaoDiaria;
      dadosResultado[1] = resultado.mediaMovel;
      dadosResultado[2] = resultado.rsiAtual;
      dadosResultado[3] = resultado.rsiComparacao;

      MPI_Send(&i, 1, MPI_INT, 0, tag, MPI_COMM_WORLD);
      MPI_Send(&ret, 1, MPI_INT, 0, tag, MPI_COMM_WORLD);
      MPI_Send(dadosResultado, 4, MPI_DOUBLE, 0, tag, MPI_COMM_WORLD);
      printf("\n%s\n", tickers[indice]);
      printf("[PROCESSO %d] Resultados no ultimo dia: Variacao Diaria=%.4f, MMS=%.4f, RSI=%.4f\n", id, dadosResultado[0], dadosResultado[1], dadosResultado[2]);
      printf("[Recomendação Paralela] \n");
      mostraRecomendacao(&resultado);
      fflush(stdout);
    }
    MPI_Finalize();
    return 0;
  } else { // id == 0 -> processo gerente
    printf("=== APLICACAO PARALELA: PREVISOES FINANCEIRAS (MPI) ===\nProcesso Gerente: Processo %d\n", id);
    printf("(1) Executar Aplicação\n(2) Executar Testes\nResposta: ");
    fflush(stdout);
    scanf("%d", &testes);
    if (testes == 2) { // executar testes
      printf("\nEscolha o teste desejado:\n(1) 2005\n(2) 2010\n(3) 2015\n(4) 2020\n Teste escolhido: ");
      fflush(stdout);
      scanf("%d", &teste);

      idArquivo = teste;
      (teste == 4) ? (nAcoes = 7) : (nAcoes = 5);
      periodo = 21;
      arquivo = (arquivos[teste]); // pega a lista de arquivos de teste


      for (i = 0; i < nAcoes; i++) {
        indicesSelecionados[i] = i;
      }
      
    } else { // executar aplicação para dados da B3
      idArquivo = 0;
      arquivo = arquivosCsvB3;
      printf("Quantas acoes deseja processar (1 a %d)? ", maxAcoes);
      fflush(stdout);
      if (scanf("%d", &nAcoes) != 1 || nAcoes < 1 || nAcoes > maxAcoes) {
        printf("[ERRO] Quantidade de acoes invalida.\n");
        return 0;
      }
      if (nAcoes == maxAcoes) {
        for (i = 0; i < maxAcoes; i++)
          indicesSelecionados[i] = i;
      } else {
        printf("Selecione as acoes a serem processadas:\n");
        for (i = 0; i < maxAcoes; i++)
          printf("  %d - %s\n", i + 1, tickers[i]);

        for (i = 0; i < nAcoes; i++)
        {
          printf("Selecione a acao %d (1 a %d): ", i + 1, maxAcoes);
          fflush(stdout);
          if (scanf("%d", &selecao) != 1 || selecao < 1 || selecao > maxAcoes)
          {
            printf("[ERRO] Selecao de acao invalida.\n");
            return 0;
          }

          indicesSelecionados[i] = selecao - 1;
          for (j = 0; j < i; j++) {
            if (indicesSelecionados[j] == indicesSelecionados[i]) {
              printf("[ERRO] A mesma acao nao pode ser selecionada mais de uma vez.\n");
              return 0;
            }
          }
        }
      }
      printf("Qual a janela do periodo de dias considerados nos calculos? ");
      fflush(stdout);
      scanf("%d", &periodo);

      for (i = 0; i < nAcoes; i++) {
        int dias = contaDiasAcao(arquivo[indicesSelecionados[i]]);
        if ((dias <= 0) || periodo > dias) {
          printf("[ERRO] Nao é possível executar a aplicação para o periodo selecionado em %s.\n", arquivo[indicesSelecionados[i]]);
          return 0;
        }
      }
    }
    if (np > 1) { // mais de um processo -> envio para processos operários (PARALELO)
      inicioClockParalelo = MPI_Wtime();
      for (i = 1; i < np; i++) {
        MPI_Send(&nAcoes, 1, MPI_INT, i, tag, MPI_COMM_WORLD);
        MPI_Send(&periodo, 1, MPI_INT, i, tag, MPI_COMM_WORLD);
        MPI_Send(&idArquivo, 1, MPI_INT, i, tag, MPI_COMM_WORLD);
        MPI_Send(indicesSelecionados, nAcoes, MPI_INT, i, tag, MPI_COMM_WORLD);
      }

      for (i = 1; i < np; i++) { // recebimento dos processos operarios
        for (indice = i - 1; indice < nAcoes; indice += np - 1) { // acoes de cada processo operario

          MPI_Recv(&indiceResultado, 1, MPI_INT, i, tag, MPI_COMM_WORLD, &st);
          MPI_Recv(&ret, 1, MPI_INT, i, tag, MPI_COMM_WORLD, &st);
          MPI_Recv(dadosResultado, 4, MPI_DOUBLE, i, tag, MPI_COMM_WORLD, &st);

          //armazena os resultados
          resultados[indiceResultado].variacaoDiaria = dadosResultado[0];
          resultados[indiceResultado].mediaMovel = dadosResultado[1];
          resultados[indiceResultado].rsiAtual = dadosResultado[2];
          resultados[indiceResultado].rsiComparacao = dadosResultado[3];

          if (!ret) {
            printf("[ERRO] O processo %d nao conseguiu processar: %s.\n", i, arquivo[indicesSelecionados[i]]);
            MPI_Finalize();
            return 1;
          }
        }
      }
      tempoParalelo = MPI_Wtime() - inicioClockParalelo; //fim do processamento paralelo
    }

    // np == 1 -> implica em apenas um processo -> processamento sequencial no gerente (SEQUENCIAL)
    inicioClockSeq = MPI_Wtime();
    for (i = 0; i < nAcoes; i++) {
      if (!processaAcao(indicesSelecionados[i], periodo, &resultadosSequencial[i], arquivo)) {
        printf("[ERRO] Nao foi possivel processar %s.\n", arquivo[indicesSelecionados[i]]);
        MPI_Finalize();
        return 1;
      }
      printf("\n%s\n", tickers[indicesSelecionados[i]]);
      printf("[PROCESSO SEQUENCIAL] Resultados no ultimo dia: Variacao Diaria=%.4f, MMS=%.4f, RSI=%.4f\n", resultadosSequencial[i].variacaoDiaria, resultadosSequencial[i].mediaMovel, resultadosSequencial[i].rsiAtual);
      printf("[Recomendação Sequencial] ");
      mostraRecomendacao(&resultadosSequencial[i]);
    }
    tempoSeq = MPI_Wtime() - inicioClockSeq;

    if (tempoParalelo > 0.0) {
      printf("\nTempo total de execucao paralela: %.6f segundos", tempoParalelo);
    }
    printf("\nTempo total de execucao sequencial: %.6f segundos\n", tempoSeq);

    if(np > 1){
      printf("Deseja executar o teste de corretude? <1>Sim <2>Nao? => ");
      fflush(stdout);
      int testeCorr;
      scanf("%d", &testeCorr);
      if (testeCorr == 1){
        verificaCorretude(resultados, resultadosSequencial, nAcoes);
      }
    }

    MPI_Finalize();
    return 0;
  }
}