#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <stdint.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define TAMANHO_NUMERO 12

/* O programa nao guarda o numero correto, so o hash dele. */
#define HASH_ALVO 0xdc3d0cbe6a25454aULL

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

uint64_t calcularHash(const char *texto) {
    uint64_t h = 0xcbf29ce484222325ULL;
    while (*texto) {
        h ^= (unsigned char)*texto++;
        h *= 0x100000001b3ULL;
    }
    return h;
}

int verificarNumero(const char *numero) {
    if (strlen(numero) != TAMANHO_NUMERO) {
        return 0;
    }

    for (int i = 0; i < TAMANHO_NUMERO; i++) {
        if (!isdigit((unsigned char)numero[i])) {
            return 0;
        }
    }

    return calcularHash(numero) == HASH_ALVO;
}

int main(void) {
    char seuNumero[128];

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); /* pra mostrar acentos corretamente */
#endif

    printf("Olá\n para liberar seu acesso digite o numero!\n");

    while (1) {
        printf("Digite o Numero: ");

        /* Se o input fechar (Ctrl+D / Ctrl+Z), sai pra não ficar em loop infinito */
        if (fgets(seuNumero, sizeof(seuNumero), stdin) == NULL) {
            break;
        }

        /* remove o \n do final */
        seuNumero[strcspn(seuNumero, "\r\n")] = '\0';

        if (verificarNumero(seuNumero)) {
            limparTela();
            printf("Acesso Liberado!\n");
            esperar(2);
            break;
        }

        printf("Numero invalido! Tente novamente.\n");
    }

    return 0;
}
