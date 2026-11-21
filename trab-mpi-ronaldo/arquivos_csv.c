#include <stdio.h>
#include <stdlib.h>
#include "arquivos_csv.h"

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