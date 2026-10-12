#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <pthread.h>
#include <semaphore.h>
#include "ler_dados_csv.h"

// Estrutura de dados da ação de uma thread
typedef struct {
    int tid;
    const char *csv_acao;
    int tamPeriodoIndices;
    DadosAcao *indicesSequencial;   // índices calculados sequencialmente para a ação
    DadosAcao *indicesParalelos; // índices calculados pela thread
    int sucesso;
} ParametrosThread;

pthread_mutex_t escritaMutex = PTHREAD_MUTEX_INITIALIZER;

sem_t semAcessoCompartilhado;

void* processar_acao(void *arg) {
    ParametrosThread *params = (ParametrosThread*) arg;
    
    // Semaforo -> acesso aos arquivos CSV compartilhados
    sem_wait(&semAcessoCompartilhado);
    
    int diasTotais = contar_dias_csv(params->csv_acao);
    if (diasTotais <= 0) {
        pthread_mutex_lock(&escritaMutex);
        printf("[Thread %d] Erro ao contar dias do arquivo: %s\n", params->tid, params->csv_acao);
        pthread_mutex_unlock(&escritaMutex);
        params->sucesso = 0;
        sem_post(&semAcessoCompartilhado);
        pthread_exit(NULL);
    }

    // Aloca a estrutura paralela para a ação correspondente
    params->indicesParalelos = alocar_dados_acao(params->csv_acao, diasTotais);
    int carregou = carregar_dados_csv(params->csv_acao, params->indicesParalelos);
    
    // Semaforo liberado
    sem_post(&semAcessoCompartilhado);

    if (!carregou) {
        params->sucesso = 0;
        pthread_exit(NULL);
    }

    DadosAcao *acao = params->indicesParalelos;
    int tamPeriodoIndices = params->tamPeriodoIndices;

    // 1. Cálculo da variação percentual do preço de fechamento em relação ao dia anterior
    acao->variacaoDiaria[0] = 0.0;
    for (int i = 1; i < acao->diasTotais; i++) {
        acao->variacaoDiaria[i] = (acao->precosFechamento[i] - acao->precosFechamento[i - 1]) / acao->precosFechamento[i - 1];
    }

    // 2. Cálculo da Média Móvel Simples (MMS)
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

    // 3. Cálculo do Índice de Força Relativa (RSI) simplificado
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

    pthread_mutex_lock(&escritaMutex); // mutex para escrita
    printf("[Thread %d] Processamento paralelo concluido para a acao: %s (%d dias)\n", 
           params->tid, acao->ticker, acao->diasTotais);
    printf("[Thread %d] Resultados calculados: Variação Diaria=%.4f, MMS=%.4f, RSI=%.4f\n", 
           params->tid, acao->variacaoDiaria[tamPeriodoIndices - 1], acao->indiceMediaMovelSimples[tamPeriodoIndices - 1], acao->rsi[tamPeriodoIndices - 1]);
    pthread_mutex_unlock(&escritaMutex);

    params->sucesso = 1;
    pthread_exit(NULL);
}

int verificar_corretude_resultados(DadosAcao *sequencial, DadosAcao *paralelo) {
    if (sequencial->diasTotais != paralelo->diasTotais) {
        return 0;
    }

    for (int i = 0; i < sequencial->diasTotais; i++) {
        // Tolerância pequena para ponto flutuante
        if ((sequencial->precosFechamento[i] != paralelo->precosFechamento[i]) ||
            (sequencial->indiceMediaMovelSimples[i] != paralelo->indiceMediaMovelSimples[i]) ||
            (sequencial->rsi[i] != paralelo->rsi[i])) {
            return 0; // Divergência encontrada
        }
    }
    return 1; // Resultados rigorosamente iguais
}

int main() {
    int nAcoes, nThreads, tamPeriodoIndices;

    printf("=== APLICACAO PARALELA: PREVISOES FINANCEIRAS (PTHREADS) ===\n");
    printf("Quantas ações deseja processar? ");
    scanf("%d", &nAcoes);
    printf("\nQuantas threads deseja utilizar? ");
    scanf("%d", &nThreads);
    printf("\nQual a janela do período de dias considerados no cálculo dos índices? ");
    scanf("%d", &tamPeriodoIndices);

    const char *acoes[] = {
        "dados_ibovespa/PETR4.SA.csv",
        "dados_ibovespa/VALE3.SA.csv",
        "dados_ibovespa/ITUB4.SA.csv",
        "dados_ibovespa/BBDC4.SA.csv",
        "dados_ibovespa/ABEV3.SA.csv",
    };

    pthread_mutex_init(&escritaMutex, NULL);
    sem_init(&semAcessoCompartilhado, 0, 2);

    pthread_t *threads = (pthread_t*) malloc(nThreads * sizeof(pthread_t));
    ParametrosThread *parametros = (ParametrosThread*) malloc(nAcoes * sizeof(ParametrosThread));

    clock_t inicioClockParalelo = clock();

    // criacao das threads -> cada thread calcula uma ação
    for (int i = 0; i < nAcoes; i++) {
        parametros[i].tid = i;
        parametros[i].csv_acao = acoes[i];
        parametros[i].tamPeriodoIndices = tamPeriodoIndices;
        parametros[i].indicesParalelos = NULL;
        parametros[i].sucesso = 0;

        pthread_create(&threads[i % nThreads], NULL, processar_acao, (void*)&parametros[i]);
    }

    // Sincronização e aguardo do término das threads usando pthread_join
    for (int i = 0; i < nThreads; i++) {
        pthread_join(threads[i], NULL);
    }

    clock_t fimClockParalelo = clock();
    double tempoParalelo = (double)(fimClockParalelo - inicioClockParalelo) / CLOCKS_PER_SEC;

    printf("\nTempo total de execucao paralela: %.6f segundos\n", tempoParalelo);


    printf("\n--- EXECUTANDO TESTE DE CORRETUDE (SEQUENCIAL vs PARALELO) ---\n");
    int corretudeGlobal = 1;

    clock_t inicioClockSequencial = clock();
    for (int i = 0; i < nAcoes; i++) {
        if (!parametros[i].sucesso) continue;

        // Processa a versão sequencial da mesma ação para comparação
        int diasTotais = contar_dias_csv(acoes[i]);
        DadosAcao *calculoSequencial = alocar_dados_acao(acoes[i], diasTotais);
        carregar_dados_csv(acoes[i], calculoSequencial);
        
        calculoSequencial->variacaoDiaria[0] = 0.0;
        for (int d = 1; d < diasTotais; d++) {
            calculoSequencial->variacaoDiaria[d] = (calculoSequencial->precosFechamento[d] - calculoSequencial->precosFechamento[d - 1]) / calculoSequencial->precosFechamento[d - 1];
        }
        for (int d = 0; d < diasTotais; d++) {
            if (d < tamPeriodoIndices - 1) {
                calculoSequencial->indiceMediaMovelSimples[d] = 0.0;
            } else {
                double soma = 0.0;
                for (int j = 0; j < tamPeriodoIndices; j++) soma += calculoSequencial->precosFechamento[d - j];
                calculoSequencial->indiceMediaMovelSimples[d] = soma / tamPeriodoIndices;
            }
        }
        for (int d = 0; d < diasTotais; d++) {
            if (d < tamPeriodoIndices) {
                calculoSequencial->rsi[d] = 50.0;
                continue;
            }
            double ganho = 0.0, perda = 0.0;
            for (int j = 0; j < tamPeriodoIndices; j++) {
                double var = calculoSequencial->variacaoDiaria[d - j];
                if (var > 0) ganho += var; else perda += -var;
            }
            if (perda == 0) calculoSequencial->rsi[d] = 100.0;
            else {
                double rs = ganho / perda;
                calculoSequencial->rsi[d] = 100.0 - (100.0 / (1.0 + rs));
            }
        }

        // Valida utilizando a função de checagem
        int resultado_acao = verificar_corretude_resultados(calculoSequencial, parametros[i].indicesParalelos);
        
        printf("Acao %s -> Corretude: %s\n", acoes[i], resultado_acao ? "APROVADO (Identico)" : "FALHA (Divergente)");
        
        if (!resultado_acao) corretudeGlobal = 0;

        liberar_dados_acao(calculoSequencial);
        liberar_dados_acao(parametros[i].indicesParalelos);
    }

    clock_t fimClockSequencial = clock();
    double tempoSequencial = (double)(fimClockSequencial - inicioClockSequencial) / CLOCKS_PER_SEC;

    printf("\nTempo total de execucao sequencial: %.6f segundos\n", tempoSequencial);

    if (corretudeGlobal) {
        printf("\nRESULTADO GERAL: A aplicacao paralela esta 100%% CORRETA em relacao a sequencial!\n");
    } else {
        printf("\nRESULTADO GERAL: Foram encontradas divergencias nos resultados.\n");
    }

    // Liberação de recursos de sincronização
    pthread_mutex_destroy(&escritaMutex);
    sem_destroy(&semAcessoCompartilhado);
    free(threads);
    free(parametros);

    return 0;
}