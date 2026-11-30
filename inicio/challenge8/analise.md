# Análise do Challenge 8

> ⚠️ **SPOILER:** este arquivo contém a solução completa do desafio. Tente resolver sozinho antes de continuar.

## Resumo

| Item | Detalhe |
|------|---------|
| Nível | 8 (engenharia reversa de formato de arquivo binário) |
| Linguagem | C |
| Plataforma | Windows (compilado com MinGW-w64 / GCC) |
| Objetivo | Forjar um arquivo `licenca.dat` que libere o modo PRO |
| Ferramentas sugeridas | Ghidra (ou leitura direta do `.c`, já que o formato é customizado), editor hexadecimal, Python |

---

## O que o código faz

1. Ao iniciar, tenta abrir `licenca.dat` na pasta atual.
2. Se o arquivo existir e tiver o tamanho certo, valida o conteúdo: assinatura mágica, versão, nome não vazio e **checksum**.
3. Se tudo bater, lê o campo `edicao`: `0` = licença gratuita válida, `1` = licença PRO.
4. Só no caso de `edicao == EDICAO_PRO` a variável global `modoPro` é ativada, liberando a opção **"2 - Exportar relatório (PRO)"**.

Formato do arquivo (22 bytes de cabeçalho + 4 bytes de checksum = 26 bytes totais, sem padding por causa do `#pragma pack(push, 1)`):

```c
typedef struct {
    char     magic[4];           /* offset 0x00: "LIC1" */
    uint8_t  versao;             /* offset 0x04 */
    uint8_t  edicao;             /* offset 0x05: 0 = gratuita, 1 = PRO */
    char     nome[16];           /* offset 0x06 */
    uint32_t checksum;           /* offset 0x16 */
} Licenca;
```

Cálculo do checksum:

```c
uint32_t calcularChecksum(const Licenca *lic) {
    const unsigned char *bytes = (const unsigned char *)lic;
    uint32_t soma = 0;
    for (size_t i = 0; i < offsetof(Licenca, checksum); i++)  // soma os 22 bytes antes do checksum
        soma += bytes[i];
    return soma + 1337;
}
```

---

## Pontos fortes

**Do ponto de vista didático:**

- Primeiro desafio do repositório focado em **engenharia reversa de formato de arquivo**, não de fluxo de execução dentro do processo — uma habilidade bem diferente (e muito usada na vida real: formatos de save game, arquivos de configuração proprietários, firmwares).
- O uso de `#pragma pack(push, 1)` é um detalhe importante: sem ele, o compilador adicionaria *padding* entre os campos para alinhamento de memória, e o arquivo no disco não corresponderia exatamente ao layout da struct em C. Reconhecer isso evita erros de offset ao montar o arquivo manualmente.
- O "checksum" aqui é deliberadamente simples (soma de bytes + constante), ensinando o padrão mais básico de verificação de integridade antes de desafios que poderiam usar CRC32 ou hashes reais.
- A struct "fecha com ela mesma": validar e forjar o checksum não depende de nenhum segredo externo ao arquivo, só de somar corretamente os bytes que você mesmo está escrevendo.

**Do ponto de vista do código:**

- Lida bem com arquivo ausente ou corrompido (`fopen` retornando `NULL`, `fread` lendo menos que o esperado), caindo graciosamente em modo gratuito em vez de travar.
- Usa `memcmp` para o campo mágico, uma forma correta de comparar bytes binários (diferente de `strcmp`, que pararia num byte `0x00` no meio dos dados).

## Pontos fracos

1. **O algoritmo de checksum é público e trivial** (soma simples + constante), sem nenhuma proteção criptográfica — qualquer um que leia o código (ou o decompile) pode recalculá-lo para qualquer conteúdo.
2. **Não há nenhuma chave secreta** envolvida: o "segredo" não é um valor, é só a fórmula, e a fórmula está inteira no executável.
3. **O programa nunca verifica a origem do arquivo** (assinatura digital, por exemplo) — só confia no conteúdo que está nele.
4. **O campo `edicao` controla tudo**: um único byte decide se o recurso PRO é liberado.

---

## Solução passo a passo

### Passo 1 — Entender o layout exato

Usando o `#pragma pack(push, 1)`, os 26 bytes do arquivo são, nesta ordem exata:

| Offset | Tamanho | Campo | Valor desejado |
|---|---|---|---|
| `0x00` | 4 bytes | `magic` | `"LIC1"` |
| `0x04` | 1 byte | `versao` | `1` |
| `0x05` | 1 byte | `edicao` | `1` (PRO) |
| `0x06` | 16 bytes | `nome` | qualquer nome não vazio, preenchido com `\0` até completar 16 bytes |
| `0x16` | 4 bytes | `checksum` | soma dos 22 bytes anteriores + `1337`, em little-endian |

### Passo 2 — Gerar o arquivo com um script

O jeito mais confiável é montar os bytes programaticamente, para não errar a soma manualmente:

```python
import struct

magic = b"LIC1"
versao = 1
edicao = 1          # EDICAO_PRO
nome = b"vinicius".ljust(16, b"\x00")

cabecalho = magic + bytes([versao, edicao]) + nome   # 22 bytes
checksum = sum(cabecalho) + 1337

licenca = cabecalho + struct.pack("<I", checksum)    # "<I" = uint32 little-endian

with open("licenca.dat", "wb") as f:
    f.write(licenca)

print(f"Checksum calculado: {checksum} (0x{checksum:X})")
```

### Passo 3 — Testar

1. Coloque o `licenca.dat` gerado na mesma pasta do `conversor_licenca.exe`.
2. Rode o programa. Deve aparecer `"Licença PRO válida."` na inicialização.
3. Escolha a opção `2` no menu — o acesso deve ser liberado.

### Caminho alternativo: patching

Sem nem tocar no arquivo, é possível ir direto no binário:

- Localizar a chamada a `carregarLicenca()` no `main` e a variável global `modoPro`.
- Fazer um patch de dado, inicializando `modoPro = 1` direto na seção `.data`, **ou**
- Fazer um patch de instrução no `if (lic.edicao == EDICAO_PRO)`, forçando o caminho que ativa `modoPro = 1` independentemente do conteúdo do arquivo (ou até sem arquivo nenhum, pulando a verificação de `fopen == NULL`).

---

## O que este desafio ensina

- Formatos de arquivo binário são, no fundo, **a mesma ideia de struct dos desafios anteriores (Challenge 7), só que serializada em disco em vez de em memória**: um layout fixo de offsets que pode ser lido e escrito byte a byte.
- `#pragma pack(push, 1)` (ou equivalente) é o que garante que o layout em memória bata exatamente com o layout em disco — sem isso, o compilador pode inserir espaçamento (padding) para alinhamento, e um arquivo montado "no olho" não bateria com o que o programa espera.
- Um "checksum" não é a mesma coisa que uma assinatura criptográfica: ele detecta erros acidentais (corrupção), mas **não impede falsificação deliberada**, porque qualquer um que conheça a fórmula pode calcular o valor certo para qualquer conteúdo novo.
- Forjar um arquivo de licença é um processo de **engenharia reversa de formato → reconstrução**, diferente de patching (que modifica o programa) ou de quebra de senha (que descobre um valor único) — uma terceira categoria de técnica no repositório.

## Como o desafio poderia ser mais difícil

- Trocar a soma simples por um CRC32 ou hash criptográfico real, exigindo reimplementar um algoritmo mais complexo para forjar o checksum.
- Incluir uma chave secreta embutida no programa (ou assinatura HMAC), de forma que calcular o checksum sem conhecer a chave fosse inviável sem antes extraí-la do binário.
- Validar também metadados do arquivo (data de criação, nome do computador), dificultando a reutilização de uma licença forjada em outra máquina.
- Criptografar o conteúdo do arquivo além de somar o checksum, exigindo decifrar antes de poder montar um arquivo válido.