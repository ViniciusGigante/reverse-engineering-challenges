#include <stdio.h>
#include <string.h>
#include <windows.h>

#define PIPE_NOME "\\\\.\\pipe\\miniservidor"

/* Formato da mensagem trocada com o miniservidor.
   O cliente não conhece a senha correta, só sabe montar o pedido
   e interpretar a resposta. */
#pragma pack(push, 1)
typedef struct {
    char usuario[32];
    char senha[16];
} Pedido;

typedef struct {
    int  ok;       /* 1 = acesso concedido, 0 = negado */
    char selo[256]; /* só vem preenchido quando ok == 1 */
} Resposta;
#pragma pack(pop)

void esperar(int segundos) {
    Sleep(segundos * 1000);
}

/* Conecta no pipe, envia o pedido e lê a resposta.
   Retorna 0 se não conseguiu nem se conectar ao miniservidor. */
int enviarPedido(const Pedido *pedido, Resposta *resposta) {
    HANDLE pipe;

    while (1) {
        pipe = CreateFileA(
            PIPE_NOME,
            GENERIC_READ | GENERIC_WRITE,
            0, NULL, OPEN_EXISTING, 0, NULL);

        if (pipe != INVALID_HANDLE_VALUE) {
            break;
        }

        if (GetLastError() != ERROR_PIPE_BUSY) {
            printf("Não foi possível conectar ao miniservidor.\n");
            printf("Ele está rodando? (NAOACESSE/miniservidor.exe)\n");
            return 0;
        }

        /* Pipe ocupado por outro cliente: espera a vez */
        WaitNamedPipeA(PIPE_NOME, 2000);
    }

    DWORD escritos, lidos;

    WriteFile(pipe, pedido, sizeof(Pedido), &escritos, NULL);
    ReadFile(pipe, resposta, sizeof(Resposta), &lidos, NULL);

    CloseHandle(pipe);
    return 1;
}

int main(void) {
    Pedido pedido;
    Resposta resposta;

    SetConsoleOutputCP(CP_UTF8); /* pra mostrar acentos corretamente */

    printf("Olá\n para liberar seu acesso informe usuário e senha!\n");
    printf("(quem valida é o miniservidor; este programa não guarda a senha)\n\n");

    while (1) {
        memset(&pedido, 0, sizeof(pedido));

        printf("Usuário: ");
        if (fgets(pedido.usuario, sizeof(pedido.usuario), stdin) == NULL) {
            break;
        }
        pedido.usuario[strcspn(pedido.usuario, "\r\n")] = '\0';

        printf("Senha (PIN de 4 dígitos): ");
        if (fgets(pedido.senha, sizeof(pedido.senha), stdin) == NULL) {
            break;
        }
        pedido.senha[strcspn(pedido.senha, "\r\n")] = '\0';

        memset(&resposta, 0, sizeof(resposta));

        if (!enviarPedido(&pedido, &resposta)) {
            return 1;
        }

        if (resposta.ok) {
            printf("\n%s\n\n", resposta.selo);
            printf("Acesso Liberado!\n");
            esperar(2);
            break;
        }

        printf("Acesso negado pelo miniservidor.\n\n");
    }

    return 0;
}
