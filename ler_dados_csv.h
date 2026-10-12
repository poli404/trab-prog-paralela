#ifndef CSV_LOADER_H
#define CSV_LOADER_H

// Estrutura para armazenar os dados de cotação e os indicadores de uma ação
typedef struct {
    char ticker[50];
    int diasTotais;
    double *precosAbertura;
    double *precosFechamento;
    double *precos_maximo;
    double *precos_minimo;
    double *variacaoDiaria;
    double *indiceMediaMovelSimples; 
    double *rsi;                 
} DadosAcao;

DadosAcao* alocar_dados_acao(const char *ticker, int diasTotais);
void liberar_dados_acao(DadosAcao *acao);
int contar_dias_csv(const char *nome_arquivo);
int carregar_dados_csv(const char *nome_arquivo, DadosAcao *acao);

#endif