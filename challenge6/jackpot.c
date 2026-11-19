#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <time.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define FICHAS_INICIAIS 5
#define NUM_SIMBOLOS    6

/* Estado do gerador: muda a cada rolo sorteado */
uint32_t estado = 0;

/* Fichas do jogador: cada giro custa uma */
int fichas = FICHAS_INICIAIS;

const char *simbolos[NUM_SIMBOLOS] = {
    "CEREJA", "LIMAO", "SINO", "ESTRELA", "DIAMANTE", "SETE"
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

/* Gerador congruencial linear (LCG): estado = estado * A + C (mod 2^32) */
uint32_t proximoAleatorio(void) {
    estado = estado * 1664525u + 1013904223u;
    return estado;
}

/* Sorteia um símbolo usando os bits altos do estado */
int sortearRolo(void) {
    return (int)((proximoAleatorio() >> 16) % NUM_SIMBOLOS);
}

int verificarJackpot(int a, int b, int c) {
    return (a == b) && (b == c);
}

int main(void) {
    char entrada[128];

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); /* pra mostrar acentos corretamente */
#endif

    estado = (uint32_t)time(NULL);

    printf("Olá\n bem-vindo ao Cassino!\n");
    printf("Tire 3 símbolos iguais para ganhar o JACKPOT e liberar seu acesso.\n");

    while (1) {
        if (fichas <= 0) {
            printf("Suas fichas acabaram! Fim de jogo.\n");
            break;
        }

        printf("\nFichas: %d | Pressione ENTER para girar (custa 1 ficha): ", fichas);

        /* Se o input fechar (Ctrl+D / Ctrl+Z), sai pra não ficar em loop infinito */
        if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
            break;
        }

        fichas--;

        int r1 = sortearRolo();
        int r2 = sortearRolo();
        int r3 = sortearRolo();

        printf("[ %s ] [ %s ] [ %s ]\n", simbolos[r1], simbolos[r2], simbolos[r3]);

        if (verificarJackpot(r1, r2, r3)) {
            esperar(1);
            limparTela();
            printf("JACKPOT! Acesso Liberado!\n");
            esperar(2);
            break;
        }

        printf("Não foi dessa vez...\n");
    }

    return 0;
}