# Análise do Challenge 4

> ⚠️ **SPOILER:** este arquivo contém a solução completa do desafio. Tente resolver sozinho antes de continuar.

## Resumo

| Item | Detalhe |
|------|---------|
| Nível | 4 (validação por hash, sem o valor original) |
| Linguagem | C |
| Plataforma | Windows (compilado com MinGW-w64 / GCC) |
| Objetivo | Liberar o acesso sem conhecer o número original de 12 dígitos |
| Ferramentas sugeridas | Ghidra, x64dbg |

---

## O que o código faz

1. Pede um número de 12 dígitos.
2. Valida duas coisas antes de calcular qualquer coisa: o tamanho (`strlen == 12`) e se todos os caracteres são dígitos (`isdigit`).
3. Calcula um **hash FNV-1a de 64 bits** sobre o texto digitado.
4. Compara esse hash com uma constante fixa, `HASH_ALVO`, embutida no binário.
5. Se o hash bater, libera o acesso — o programa **nunca guarda nem compara o número em si**, só o resultado da função de hash.

Trecho central:

```c
#define HASH_ALVO 0xdc3d0cbe6a25454aULL

uint64_t calcularHash(const char *texto) {
    uint64_t h = 0xcbf29ce484222325ULL;   // offset basis do FNV-1a
    while (*texto) {
        h ^= (unsigned char)*texto++;
        h *= 0x100000001b3ULL;             // prime do FNV-1a
    }
    return h;
}

int verificarNumero(const char *numero) {
    if (strlen(numero) != TAMANHO_NUMERO) return 0;
    for (int i = 0; i < TAMANHO_NUMERO; i++)
        if (!isdigit((unsigned char)numero[i])) return 0;
    return calcularHash(numero) == HASH_ALVO;
}
```

---

## Pontos fortes

**Do ponto de vista didático:**

- Primeiro desafio do repositório em que **a análise estática não entrega a resposta de forma direta**: mesmo lendo o código todo, não existe um "número certo" escrito em lugar nenhum — só o hash dele.
- Introduz a diferença fundamental entre **validação por comparação direta** (Challenges 1 e 5, `strcmp` com a senha visível) e **validação por hash** (o segredo nunca existe em texto claro no programa).
- As constantes `0xcbf29ce484222325` e `0x100000001b3` são a assinatura clássica do algoritmo **FNV-1a**, reconhecível mesmo sem comentário no código — bom exercício de "reconhecer algoritmos conhecidos por suas constantes", a mesma habilidade usada no Challenge 6 com o LCG.
- Mostra por que, nesse caso, **engenharia reversa do dado original é inviável**: FNV-1a não é reversível (não existe "desfazer" o hash), e o espaço de busca (10¹² números de 12 dígitos) é grande demais para brute-force ingênuo em tempo razoável nesse contexto introdutório — empurrando quem resolve para a abordagem de **patch**.

**Do ponto de vista do código:**

- Valida tamanho e formato (`isdigit`) antes de gastar tempo calculando o hash.
- `fgets` com tamanho limitado e tratamento de fim de input, como nos demais desafios.

## Pontos fracos

1. **A validação inteira depende de um único `return` booleano** (`calcularHash(numero) == HASH_ALVO`), fácil de localizar pela XREF da mensagem de erro.
2. **Não há nenhuma proteção contra patch**: o fluxo de decisão é um `if` comum, sem verificação de integridade do próprio código.
3. **O hash de 64 bits, embora não reversível diretamente, ainda é curto o suficiente** para, em teoria, ser atacado por força bruta computacional (não manual) caso o objetivo fosse encontrar o número original — mas o desafio foi desenhado para ser resolvido via patch, não por esse caminho.

---

## Solução passo a passo

### Método recomendado: patching da verificação

1. No Ghidra, localize `verificarNumero` e observe que ela termina retornando o resultado de uma comparação (`calcularHash(numero) == HASH_ALVO`).
2. No assembly, isso se resume a algo como:

   ```asm
   call calcularHash
   cmp  rax, HASH_ALVO
   sete al          ; al = 1 se igual, 0 se diferente
   ```

   ou um salto condicional equivalente dependendo da forma como o compilador organizou o `main`.
3. Duas formas de patch:
   - **Forçar o retorno de `verificarNumero` para sempre `1`**: logo após o `call verificarNumero` no `main`, há um teste do valor de retorno (`test eax, eax` / `cmp eax, 0`) seguido de um salto condicional para a mensagem de erro. Invertendo esse salto (ou trocando por `NOP`), o programa aceita **qualquer número de 12 dígitos**.
   - **Alterar a constante `HASH_ALVO`** para o hash de um número que você escolher, recalculando o hash FNV-1a desse número e sobrescrevendo a constante no binário. Mais trabalhoso, mas evita mexer no fluxo de controle.
4. Teste digitando qualquer sequência de 12 dígitos (ex: `123456789012`) — com o patch de fluxo, o acesso deve ser liberado mesmo sem ser o número original.

### Caminho alternativo (não recomendado, mas válido para entender os limites): força bruta computacional

Como o hash é só de 64 bits e o espaço de entrada é restrito a 12 dígitos numéricos (10¹² combinações), é tecnicamente possível escrever um programa próprio que calcule o FNV-1a de cada combinação e pare quando encontrar o `HASH_ALVO`. Isso ilustra por que **o tamanho do espaço de busca** importa tanto quanto o algoritmo de hash em si: 10¹² é grande para tentar manualmente, mas não astronomicamente inviável para um script dedicado rodando por horas em hardware comum — diferente de um hash criptográfico de 256 bits aplicado a uma entrada de tamanho livre.

---

## O que este desafio ensina

- A diferença entre **validação por valor guardado** (Challenges 1 e 5) e **validação por hash de referência**: no segundo caso, ler o código inteiro não revela o segredo, porque o segredo nunca existiu em forma legível no programa.
- Funções de hash como FNV-1a são **determinísticas e de mão única**: fácil calcular o hash a partir do número, impossível (ou impraticável) calcular o número a partir do hash, exceto por força bruta no espaço de entradas possíveis.
- Quando a validação depende de uma comparação cujo resultado alimenta um único `if`, **o patch do fluxo de controle é frequentemente mais rápido que tentar reverter o segredo** — a mesma lição começada no Challenge 1 e aprofundada aqui, já que agora reverter o segredo nem é uma opção realista.
- Reconhecer constantes de algoritmos conhecidos (FNV-1a, LCG, CRC, etc.) pelos valores literais no código é uma habilidade recorrente em engenharia reversa.

## Como o desafio poderia ser mais difícil

- Usar uma função de hash criptográfica real (SHA-256) em vez de FNV-1a, tornando a força bruta computacional também inviável dentro do espaço de 12 dígitos (ainda seria viável, mas ilustraria melhor por que hashes maiores/mais lentos — como bcrypt — dificultam ainda mais).
- Verificar a integridade do próprio código antes de aceitar a entrada (impedindo patch simples no fluxo).
- Dividir a validação em múltiplas funções, cada uma checando uma parte do hash, dificultando localizar um único ponto de patch.
- Calcular o hash de forma distribuída/ofuscada (várias operações intercaladas com o resto do programa), dificultando isolar `calcularHash` no decompilador.