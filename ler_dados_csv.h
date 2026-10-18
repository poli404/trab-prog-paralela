#ifndef CSV_LOADER_H
#define CSV_LOADER_H

typedef struct {
    char ticker[50];
    int diasTotais;
    double *precosAbertura;
    double *precosFechamento;
    double *precoMaximo;
    double *precoMinimo;
    double *variacaoDiaria;
    double *indiceMediaMovelSimples; 
    double *rsi;                 
} DadosAcao;

DadosAcao* alocaMemoriaAcao(const char *ticker, int diasTotais);
void liberaMemoriaAcao(DadosAcao *acao);
int contaDiasAcao(const char *arquivo);
int leArquivoCSV(const char *arquivo, DadosAcao *acao);

#endif