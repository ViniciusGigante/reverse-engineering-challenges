/* ====================================================================
   NÃO ACESSE ESTE ARQUIVO SE VOCÊ ESTÁ RESOLVENDO O CHALLENGE 10.

   Este programa simula o lado "servidor" do desafio. Na história dele,
   representa algo que roda em outra máquina, fora do alcance de quem
   está atacando. Ler este código, abrir o miniservidor.exe no Ghidra
   ou anexar um depurador nele quebra essa simulação.

   Regra de honra do desafio: resolva mexendo apenas em login.c/login.exe
   e na comunicação entre os dois processos (o named pipe).
   ==================================================================== */

#include <stdio.h>
#include <string.h>
#include <windows.h>

#define PIPE_NOME "\\\\.\\pipe\\miniservidor"

/* Mesmo formato de mensagem definido em login.c, cada lado com a sua
   própria cópia, como dois sistemas reais implementando o mesmo contrato. */
#pragma pack(push, 1)
typedef struct {
    char usuario[32];
    char senha[16];
} Pedido;

typedef struct {
    int  ok;
    char selo[256];
} Resposta;
#pragma pack(pop)

const char *USUARIO_VALIDO = "admin";
const char *SENHA_VALIDA   = "7429";

const char *SELO =
    "+----------------------------+\n"
    "|      *** VALIDADO ***      |\n"
    "|     miniservidor v1.0      |\n"
    "+----------------------------+";

void tratarConexao(HANDLE pipe) {
    Pedido pedido;
    Resposta resposta;
    DWORD lidos, escritos;

    memset(&pedido, 0, sizeof(pedido));
    memset(&resposta, 0, sizeof(resposta));

    if (!ReadFile(pipe, &pedido, sizeof(pedido), &lidos, NULL)) {
        return;
    }

    if (strcmp(pedido.usuario, USUARIO_VALIDO) == 0 &&
        strcmp(pedido.senha, SENHA_VALIDA) == 0) {
        resposta.ok = 1;
        strcpy(resposta.selo, SELO);
        printf("[miniservidor] %s -> ACESSO CONCEDIDO\n", pedido.usuario);
    } else {
        resposta.ok = 0;
        printf("[miniservidor] %s/%s -> NEGADO\n", pedido.usuario, pedido.senha);
    }

    WriteFile(pipe, &resposta, sizeof(resposta), &escritos, NULL);
}

int main(void) {
    printf("miniservidor rodando. Aguardando conexões em %s\n", PIPE_NOME);
    printf("(deixe esta janela aberta e rode o login.exe em outro terminal)\n\n");

    while (1) {
        HANDLE pipe = CreateNamedPipeA(
            PIPE_NOME,
            PIPE_ACCESS_DUPLEX,
            PIPE_TYPE_BYTE | PIPE_READMODE_BYTE | PIPE_WAIT,
            PIPE_UNLIMITED_INSTANCES,
            sizeof(Resposta), sizeof(Pedido),
            0, NULL);

        if (pipe == INVALID_HANDLE_VALUE) {
            printf("Erro ao criar o pipe.\n");
            return 1;
        }

        BOOL conectado = ConnectNamedPipe(pipe, NULL)
            ? TRUE
            : (GetLastError() == ERROR_PIPE_CONNECTED);

        if (conectado) {
            tratarConexao(pipe);
        }

        DisconnectNamedPipe(pipe);
        CloseHandle(pipe);
    }

    return 0;
}
