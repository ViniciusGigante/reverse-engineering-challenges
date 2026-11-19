#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define TAMANHO_SENHA 13
#define CHAVE 0x25

/* A senha não fica escrita em texto puro: estes bytes foram "embaralhados" */
unsigned char dados[TAMANHO_SENHA] = {
    0x55, 0x4c, 0x4b, 0x42, 0x50, 0x4c, 0x48, 0x53, 0x4a, 0x44, 0x41, 0x4a, 0x57
};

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

int main(void) {
    char suaSenha[128];
    char chaveUltraSecreta[TAMANHO_SENHA + 1];

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); /* pra mostrar acentos corretamente */
#endif

    /* Desembaralha a senha em tempo de execução */
    for (int i = 0; i < TAMANHO_SENHA; i++) {
        chaveUltraSecreta[i] = dados[i] ^ CHAVE;
    }
    chaveUltraSecreta[TAMANHO_SENHA] = '\0';

    printf("Olá\n para liberar seu acesso digite a senha!\n");

    while (1) {
        printf("Digite a Senha: ");

        /* Se o input fechar (Ctrl+D / Ctrl+Z), sai pra não ficar em loop infinito */
        if (fgets(suaSenha, sizeof(suaSenha), stdin) == NULL) {
            break;
        }

        /* remove o \n do final */
        suaSenha[strcspn(suaSenha, "\r\n")] = '\0';

        if (strcmp(suaSenha, chaveUltraSecreta) == 0) {
            limparTela();
            printf("Acesso Liberado!\n");
            esperar(2);
            break;
        }

        printf("Senha incorreta! Tente novamente.\n");
    }

    return 0;
}