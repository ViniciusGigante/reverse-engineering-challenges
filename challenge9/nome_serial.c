#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define NOME_MIN 3
#define NOME_MAX 20

void limparTela(void) {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

void esperar(int segundos) {
#ifdef _WIN32
    Sleep(segundos * 1000);
#else
    sleep(segundos);
#endif
}

/* Gera o serial esperado a partir do nome */
void gerarSerial(const char *nome, char *saida) {
    uint32_t h = 0x1337;

    for (size_t i = 0; nome[i] != '\0'; i++) {
        h += (unsigned char)nome[i] * (uint32_t)(i + 1);
        h = (h << 3) | (h >> 29); /* rotação de 3 bits à esquerda */
    }

    h ^= 0xC0FFEE;

    sprintf(saida, "%08X", h);
}

int verificarSerial(const char *nome, const char *serial) {
    char esperado[9];
    size_t tamanho = strlen(nome);

    if (tamanho < NOME_MIN || tamanho > NOME_MAX) {
        return 0;
    }

    gerarSerial(nome, esperado);

    return strcmp(serial, esperado) == 0;
}

int main(void) {
    char nome[128];
    char serial[128];

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); /* pra mostrar acentos corretamente */
#endif

    printf("Olá\n para liberar seu acesso informe seu nome e o serial!\n");

    while (1) {
        printf("Nome: ");

        /* Se o input fechar (Ctrl+D / Ctrl+Z), sai pra não ficar em loop infinito */
        if (fgets(nome, sizeof(nome), stdin) == NULL) {
            break;
        }

        printf("Serial: ");

        if (fgets(serial, sizeof(serial), stdin) == NULL) {
            break;
        }

        /* remove o \n do final */
        nome[strcspn(nome, "\r\n")] = '\0';
        serial[strcspn(serial, "\r\n")] = '\0';

        if (verificarSerial(nome, serial)) {
            limparTela();
            printf("Acesso Liberado!\n");
            esperar(2);
            break;
        }

        printf("Nome ou serial inválido! Tente novamente.\n");
    }

    return 0;
}