#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define TAMANHO_NOME 32

#define ROLE_COMUM 0
#define ROLE_ADMIN 1

typedef struct {
    char nome[TAMANHO_NOME]; /* offset 0x00 */
    int  id;                 /* offset 0x20 */
    int  role;               /* offset 0x24 */
} Usuario;

/* Ponteiro global: guarda o endereço da struct alocada no heap */
Usuario *atual;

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

void criarUsuario(const char *nome) {
    atual = (Usuario *)malloc(sizeof(Usuario));
    if (atual == NULL) {
        printf("Erro de memória.\n");
        exit(1);
    }

    memset(atual, 0, sizeof(Usuario));
    strncpy(atual->nome, nome, TAMANHO_NOME - 1);
    atual->id = 1001;
    atual->role = ROLE_COMUM;
}

int main(void) {
    char entrada[128];

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); /* pra mostrar acentos corretamente */
#endif

    printf("Olá\n bem-vindo ao Sistema Interno!\n");
    printf("Digite seu nome: ");

    /* Se o input fechar (Ctrl+D / Ctrl+Z), sai pra não ficar em loop infinito */
    if (fgets(entrada, TAMANHO_NOME, stdin) == NULL) {
        return 0;
    }

    /* remove o \n do final */
    entrada[strcspn(entrada, "\r\n")] = '\0';

    criarUsuario(entrada);

    printf("Usuário criado. Digite 'ajuda' para ver os comandos.\n");

    while (1) {
        printf("> ");

        if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
            break;
        }

        entrada[strcspn(entrada, "\r\n")] = '\0';

        if (strcmp(entrada, "ajuda") == 0) {
            printf("Comandos: ajuda, quem, sair\n");
        } else if (strcmp(entrada, "quem") == 0) {
            printf("Nome: %s | ID: %d | Nível: %s\n",
                   atual->nome,
                   atual->id,
                   atual->role == ROLE_ADMIN ? "admin" : "comum");
        } else if (strcmp(entrada, "cofre") == 0) {
            if (atual->role == ROLE_ADMIN) {
                limparTela();
                printf("Acesso Liberado!\n");
                esperar(2);
                break;
            }
            printf("Permissão negada.\n");
        } else if (strcmp(entrada, "sair") == 0) {
            break;
        } else {
            printf("Comando desconhecido.\n");
        }
    }

    free(atual);
    return 0;
}