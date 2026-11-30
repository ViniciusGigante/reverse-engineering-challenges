# Análise do Challenge 9

> ⚠️ **SPOILER:** este arquivo contém a solução completa do desafio. Tente resolver sozinho antes de continuar.

## Resumo

| Item | Detalhe |
|------|---------|
| Nível | 9 (keygen — reconstrução de algoritmo gerador) |
| Linguagem | C |
| Plataforma | Windows (compilado com MinGW-w64 / GCC) |
| Objetivo | Escrever um programa próprio que gere um serial válido para **qualquer** nome |
| Ferramentas sugeridas | Ghidra (ou leitura direta do `.c`), Python/C para o keygen |

---

## O que o código faz

1. Pede um nome (3 a 20 caracteres) e um serial.
2. Calcula o serial **esperado** a partir do nome, usando uma função própria (`gerarSerial`).
3. Compara o serial calculado com o que foi digitado (`strcmp`).
4. Libera o acesso só se forem idênticos.

O algoritmo gerador:

```c
void gerarSerial(const char *nome, char *saida) {
    uint32_t h = 0x1337;

    for (size_t i = 0; nome[i] != '\0'; i++) {
        h += (unsigned char)nome[i] * (uint32_t)(i + 1);
        h = (h << 3) | (h >> 29);   // rotação de 3 bits à esquerda (ROL de 32 bits)
    }

    h ^= 0xC0FFEE;

    sprintf(saida, "%08X", h);       // formata como 8 dígitos hexadecimais maiúsculos
}
```

---

## Pontos fortes

**Do ponto de vista didático:**

- Diferente de todos os desafios anteriores, aqui **não existe um valor fixo para "achar"** — o objetivo é reconstruir o **algoritmo** e reproduzi-lo, não extrair um dado estático do binário. É o salto conceitual central do desafio: de "achar o segredo" para "entender e reimplementar a função".
- Introduz **rotação de bits** (`(h << 3) | (h >> 29)`), uma operação comum em algoritmos de hash e criptografia leve, que no Ghidra aparece como duas instruções de shift combinadas por `OR` (ou diretamente como `ROL`, dependendo da otimização do compilador).
- Mistura operações dependentes da **posição do caractere** (`i + 1` multiplicando o valor ASCII), o que faz o mesmo caractere contribuir de forma diferente dependendo de onde está no nome — importante perceber isso para não escrever um keygen que ignore a posição.
- É o desafio mais próximo de um **keygen real**: o objetivo final é produzir uma ferramenta externa e independente do binário original, que funcione para qualquer entrada válida.

**Do ponto de vista do código:**

- Valida o tamanho do nome antes de gerar/comparar o serial, evitando operações desnecessárias.
- Usa um buffer de tamanho fixo e correto para o serial (`char esperado[9]`: 8 dígitos hex + terminador nulo).

## Pontos fracos

1. **O algoritmo gerador está inteiro no binário**, sem nenhuma parte dependente de um segredo externo (como uma chave privada) — tudo que é preciso para reproduzir a função está ali.
2. **A função é determinística e sem estado aleatório**: o mesmo nome sempre produz o mesmo serial, então basta reimplementar a lógica exatamente.
3. **Não há limite de tentativas nem atraso entre elas**, então mesmo sem entender o algoritmo seria possível (embora extremamente lento) tentar por força bruta — mas o espaço de 8 dígitos hexadecimais (2³² possibilidades) torna isso inviável na prática, reforçando que o caminho certo é reconstruir o algoritmo.

---

## Solução passo a passo

### Passo 1 — Ler o algoritmo (estático ou pelo decompilado)

Encontre a função equivalente a `gerarSerial` no Ghidra (vai aparecer com nomes genéricos de variável, mas a mesma sequência de operações: inicialização com uma constante, loop por caractere, soma ponderada pela posição, rotação de bits, XOR final, formatação em hexadecimal).

### Passo 2 — Reimplementar a função em uma ferramenta própria

O ponto central do desafio é que o **keygen não "quebra" nada em tempo de execução** — ele é um programa separado que calcula o mesmo resultado:

```python
def gerar_serial(nome: str) -> str:
    h = 0x1337
    for i, ch in enumerate(nome):
        h = (h + ord(ch) * (i + 1)) & 0xFFFFFFFF
        h = ((h << 3) | (h >> 29)) & 0xFFFFFFFF   # rotação de 3 bits, 32 bits
    h ^= 0xC0FFEE
    return f"{h:08X}"

nome = input("Nome: ")
print("Serial:", gerar_serial(nome))
```

Pontos de atenção na reimplementação:

- Em C, `uint32_t` estoura e "dá a volta" (*wraparound*) automaticamente nos 32 bits; em Python, é preciso aplicar `& 0xFFFFFFFF` manualmente após cada soma e rotação para simular o mesmo comportamento.
- A rotação (`ROL` de 3 bits em 32 bits) precisa preservar os bits que "saem" por cima e "entram" por baixo — por isso `(h << 3) | (h >> 29)`, e não só `h << 3`.
- O formato de saída é hexadecimal maiúsculo com 8 dígitos (`%08X`), incluindo zeros à esquerda se necessário.

### Passo 3 — Testar

1. Rode o `nome_serial.exe`, digite um nome qualquer (ex: `teste`).
2. Rode o keygen com o mesmo nome e pegue o serial gerado.
3. Digite esse serial no programa original — o acesso deve ser liberado.
4. Repita com nomes diferentes para confirmar que o keygen funciona de forma geral, não só para um caso específico.

---

## O que este desafio ensina

- A diferença entre **extrair um segredo estático** (senha, licença) e **reconstruir uma função geradora** — aqui, "resolver" significa produzir uma ferramenta que funcione para qualquer entrada, não encontrar um valor único.
- Como ler e reproduzir **operações bit a bit** (shift, rotação, XOR) fora da linguagem original, prestando atenção às diferenças de comportamento entre C (overflow automático em tipos sem sinal) e linguagens de alto nível como Python (inteiros de precisão arbitrária, exigindo mascaramento manual).
- Algoritmos que combinam o **valor** de cada elemento com sua **posição** na sequência (`nome[i] * (i+1)`) produzem resultados sensíveis à ordem dos caracteres — uma técnica comum em checksums e funções de hash simples.
- Esse é o tipo de desafio mais próximo de crackmes reais de "serial/keygen", muito comuns historicamente em softwares shareware.

## Como o desafio poderia ser mais difícil

- Incorporar uma chave secreta fixa (não só constantes públicas como `0x1337`/`0xC0FFEE`) que precisasse ser extraída do binário antes de reimplementar o keygen.
- Usar uma função de mão única de verdade (hash criptográfico) em vez de operações reversíveis/reconstrutíveis diretamente, exigindo técnicas diferentes (ou tornando o keygen externo impossível, só patch).
- Incluir múltiplas rodadas ou uma tabela de substituição (S-box) no algoritmo, aumentando a complexidade de replicar exatamente.
- Validar o serial em formato diferente de texto simples (por exemplo, incluindo um checksum do próprio serial), adicionando uma camada extra de verificação.