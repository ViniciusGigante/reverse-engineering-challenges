#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

const char *chaveUltraSecreta = "calcaerguida";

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

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); /* pra mostrar acentos corretamente */
#endif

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