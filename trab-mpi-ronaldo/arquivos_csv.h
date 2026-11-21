#ifndef ARQUIVOS_CSV_H
#define ARQUIVOS_CSV_H

#define maxAcoes 7

typedef const char **tipoLista;

extern const char *tickers[maxAcoes];
extern const char *arquivosCsvB3[maxAcoes];
extern const char *arquivosCsvTeste05[5];
extern const char *arquivosCsvTeste10[5];
extern const char *arquivosCsvTeste15[5];
extern const char *arquivosCsvTeste20[maxAcoes];
extern const tipoLista arquivos[5];

#endif