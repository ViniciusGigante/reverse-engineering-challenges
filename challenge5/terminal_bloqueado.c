#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define MAX_TENTATIVAS 3

const char *chaveUltraSecreta = "calcaerguida";

/* Estado global do terminal: contador de erros e flag de bloqueio */
int tentativas = 0;
int bloqueado = 0;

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
    printf("Atenção: você tem %d tentativas.\n", MAX_TENTATIVAS);

    while (1) {
        printf("Digite a Senha: ");

        /* Se o input fechar (Ctrl+D / Ctrl+Z), sai pra não ficar em loop infinito */
        if (fgets(suaSenha, sizeof(suaSenha), stdin) == NULL) {
            break;
        }

        /* remove o \n do final */
        suaSenha[strcspn(suaSenha, "\r\n")] = '\0';

        /* Terminal bloqueado: nem chega a comparar a senha */
        if (bloqueado) {
            printf("TERMINAL BLOQUEADO!\n");
            continue;
        }

        if (strcmp(suaSenha, chaveUltraSecreta) == 0) {
            limparTela();
            printf("Acesso Liberado!\n");
            esperar(2);
            break;
        }

        tentativas++;

        if (tentativas >= MAX_TENTATIVAS) {
            bloqueado = 1;
            printf("Muitas tentativas! Terminal bloqueado.\n");
        } else {
            printf("Senha incorreta! Restam %d tentativa(s).\n",
                   MAX_TENTATIVAS - tentativas);
        }
    }

    return 0;
}