#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define TAMANHO_SERIAL 8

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

int verificarSerial(const char *serial) {
    int soma = 0;

    if (strlen(serial) != TAMANHO_SERIAL) {
        return 0;
    }

    for (int i = 0; i < TAMANHO_SERIAL; i++) {
        if (!isdigit((unsigned char)serial[i])) {
            return 0;
        }
        soma += serial[i] - '0';
    }

    if (soma != 40) {
        return 0;
    }

    if ((serial[0] - '0') % 2 != 0) {
        return 0;
    }

    if (serial[TAMANHO_SERIAL - 1] != serial[0]) {
        return 0;
    }

    return 1;
}

int main(void) {
    char seuSerial[128];

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); /* pra mostrar acentos corretamente */
#endif

    printf("Olá\n para liberar seu acesso digite o serial!\n");

    while (1) {
        printf("Digite o Serial: ");

        /* Se o input fechar (Ctrl+D / Ctrl+Z), sai pra não ficar em loop infinito */
        if (fgets(seuSerial, sizeof(seuSerial), stdin) == NULL) {
            break;
        }

        /* remove o \n do final */
        seuSerial[strcspn(seuSerial, "\r\n")] = '\0';

        if (verificarSerial(seuSerial)) {
            limparTela();
            printf("Acesso Liberado!\n");
            esperar(2);
            break;
        }

        printf("Serial inválido! Tente novamente.\n");
    }

    return 0;
}