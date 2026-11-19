#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <stdint.h>
#include <stddef.h>

#ifdef _WIN32
#include <windows.h>
#else
#include <unistd.h>
#endif

#define ARQUIVO_LICENCA "licenca.dat"
#define TAMANHO_NOME    16
#define VERSAO_FORMATO  1
#define EDICAO_GRATIS   0
#define EDICAO_PRO      1

/* Formato do arquivo de licença (sem padding entre os campos) */
#pragma pack(push, 1)
typedef struct {
    char     magic[4];          /* offset 0x00: "LIC1" */
    uint8_t  versao;            /* offset 0x04 */
    uint8_t  edicao;            /* offset 0x05: 0 = gratuita, 1 = PRO */
    char     nome[TAMANHO_NOME];/* offset 0x06 */
    uint32_t checksum;          /* offset 0x16 */
} Licenca;
#pragma pack(pop)

/* Estado global: define quais recursos estão liberados */
int modoPro = 0;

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

/* Soma de todos os bytes anteriores ao campo checksum, mais uma constante */
uint32_t calcularChecksum(const Licenca *lic) {
    const unsigned char *bytes = (const unsigned char *)lic;
    uint32_t soma = 0;

    for (size_t i = 0; i < offsetof(Licenca, checksum); i++) {
        soma += bytes[i];
    }

    return soma + 1337;
}

int verificarLicenca(const Licenca *lic) {
    if (memcmp(lic->magic, "LIC1", 4) != 0) {
        return 0;
    }

    if (lic->versao != VERSAO_FORMATO) {
        return 0;
    }

    if (lic->nome[0] == '\0') {
        return 0;
    }

    return calcularChecksum(lic) == lic->checksum;
}

void carregarLicenca(void) {
    Licenca lic;
    FILE *f = fopen(ARQUIVO_LICENCA, "rb");

    if (f == NULL) {
        printf("Nenhuma licença encontrada. Modo gratuito.\n");
        return;
    }

    if (fread(&lic, sizeof(Licenca), 1, f) != 1) {
        fclose(f);
        printf("Arquivo de licença corrompido. Modo gratuito.\n");
        return;
    }
    fclose(f);

    if (!verificarLicenca(&lic)) {
        printf("Licença inválida. Modo gratuito.\n");
        return;
    }

    if (lic.edicao == EDICAO_PRO) {
        modoPro = 1;
        printf("Licença PRO válida.\n");
    } else {
        printf("Licença gratuita válida.\n");
    }
}

void converterTemperatura(void) {
    char entrada[128];
    double celsius;

    printf("Temperatura em Celsius: ");
    if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
        return;
    }

    if (sscanf(entrada, "%lf", &celsius) != 1) {
        printf("Valor inválido.\n");
        return;
    }

    printf("%.1f C = %.1f F\n", celsius, celsius * 9.0 / 5.0 + 32.0);
}

int main(void) {
    char entrada[128];

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8); /* pra mostrar acentos corretamente */
#endif

    printf("Olá\n bem-vindo ao Conversor!\n");

    carregarLicenca();

    while (1) {
        printf("\n1 - Converter Celsius para Fahrenheit\n");
        printf("2 - Exportar relatório (PRO)\n");
        printf("3 - Sair\n");
        printf("Escolha: ");

        /* Se o input fechar (Ctrl+D / Ctrl+Z), sai pra não ficar em loop infinito */
        if (fgets(entrada, sizeof(entrada), stdin) == NULL) {
            break;
        }

        entrada[strcspn(entrada, "\r\n")] = '\0';

        if (strcmp(entrada, "1") == 0) {
            converterTemperatura();
        } else if (strcmp(entrada, "2") == 0) {
            if (modoPro) {
                limparTela();
                printf("Acesso Liberado!\n");
                esperar(2);
                break;
            }
            printf("Recurso disponível apenas na edição PRO.\n");
        } else if (strcmp(entrada, "3") == 0) {
            break;
        } else {
            printf("Opção inválida.\n");
        }
    }

    return 0;
}