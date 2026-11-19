# Análise do Challenge 3

> ⚠️ **SPOILER:** este arquivo contém a solução completa do desafio. Tente resolver sozinho antes de continuar.

## Resumo

| Item | Detalhe |
|------|---------|
| Nível | 3 (iniciante / intermediário) |
| Linguagem | C |
| Plataforma | Windows (compilado com MinGW-w64 / GCC) |
| Objetivo | Descobrir como gerar um serial válido |
| Ferramentas sugeridas | Ghidra, x64dbg, Python |

---

## O que mudou em relação ao Challenge 2

Nos níveis anteriores existia **uma** resposta certa e o desafio era encontrá-la (guardada no nível 1, escondida no nível 2). Aqui não existe uma resposta única: o programa aceita qualquer serial que obedeça a uma **regra**. Em vez de achar um valor, é preciso entender o algoritmo e produzir um número que o satisfaça. Isso é um *keygen*.

Além disso, a mensagem de erro tem um acento ("inválido"), o que atrapalha a busca por strings no Ghidra. Isso é proposital e ensina algo (veja abaixo).

## O que o código faz

1. Pede um serial com `fgets` e remove o `\n` do final.
2. Passa o texto digitado para a função `verificarSerial`.
3. Se a função devolver algo diferente de `0`, mostra **"Acesso Liberado!"**.
4. Se devolver `0`, mostra **"Serial inválido! Tente novamente."** e pede de novo.

A função `verificarSerial` aplica as regras em cadeia (todas precisam ser verdadeiras):

| Regra | Descrição |
|-------|-----------|
| 1 | O serial tem exatamente 8 caracteres |
| 2 | Todos os caracteres são dígitos de `0` a `9` |
| 3 | A soma dos 8 dígitos é igual a **40** (`0x28`) |
| 4 | O primeiro dígito é **par** |
| 5 | O último dígito é **igual ao primeiro** |

Trecho central do código:

```c
int verificarSerial(const char *serial) {
    int soma = 0;

    if (strlen(serial) != 8) return 0;

    for (int i = 0; i < 8; i++) {
        if (!isdigit((unsigned char)serial[i])) return 0;
        soma += serial[i] - '0';
    }

    if (soma != 40) return 0;
    if ((serial[0] - '0') % 2 != 0) return 0;
    if (serial[7] != serial[0]) return 0;

    return 1;
}
```

---

## Pontos fortes

- Não existe senha escrita nem escondida: `strings` e a decodificação de bytes não ajudam.
- Existem 186.340 seriais válidos, então copiar um valor não é o caminho: é preciso entender a regra.
- A lógica fica separada em uma função própria, o que ensina a seguir uma chamada.
- Continua usando `fgets` com tamanho limitado, o que evita estouro de buffer.

## Pontos fracos

1. **As regras são simples e todas visíveis** em uma única função curta, sem ofuscação.
2. **Os nomes das funções continuam no executável** (`main`, `verificarSerial`), então é fácil navegar até a validação.
3. **A decisão ainda fica em um único salto condicional** no `main`, então o patching continua funcionando.
4. **Não há limite de tentativas.**
5. **As regras se combinam de forma previsível** (primeiro e último iguais, soma fixa), o que facilita montar um serial à mão.

---

## Solução passo a passo

### 1. Chegar até a função de validação (Ghidra)

A mensagem de erro tem acento, e o Ghidra **não reconhece como string** textos com bytes não-ASCII. Por isso o *Defined Strings* e o *For Strings* não a encontram, e no decompilador ela aparece como `DAT_...`. Dois caminhos funcionam:

**Pela busca em memória (bytes brutos):**

1. Abra **Search → Memory**, formato **String**, e busque `Serial inv` (a parte antes do acento, que é o começo da mensagem).
2. Dê duplo clique no resultado e use **References → Show References to Address** (`Ctrl+Shift+F`).
3. A lista mostra o uso dentro do `main`. Vá até lá.

**Pela árvore de símbolos:** em **Symbol Tree → Functions**, abra o `main` direto.

Dica: para ver a mensagem com o acento certo, clique direito no endereço → **Data → Choose Data Type** → `string-utf8`.

### 2. Ler o `main`

```c
uVar3 = verificarSerial(local_88);
if ((int)uVar3 != 0) break;
puts(&DAT_14000a070);
```

A linha mais importante é a chamada de `verificarSerial`: ela liga o que foi digitado (`local_88`) ao resultado que o `if` usa. Dê duplo clique na função para entrar nela.

### 3. Ler `verificarSerial`

```c
sVar1 = strlen(param_1);
if (sVar1 == 8) {
  for (local_10 = 0; local_10 < 8; local_10 = local_10 + 1) {
    if (9 < (byte)param_1[local_10] - 0x30) {
      return 0;
    }
    local_c = local_c + param_1[local_10] + -0x30;
  }
  if (local_c == 0x28) {
    if (((int)*param_1 - 0x30U & 1) == 0) {
      if (param_1[7] == *param_1) {
        uVar2 = 1;
      }
      ...
```

Como ler:

- `0x30` é o `'0'` em ASCII. Subtrair `0x30` de um caractere o converte no dígito que ele representa.
- `9 < (byte)c - 0x30` é o teste de "não é dígito": o `byte` é sem sinal, então caracteres abaixo de `'0'` também dão um valor maior que 9.
- `local_c + param_1[i] + -0x30` é uma **soma** do valor de cada dígito em `local_c`.
- `local_c == 0x28` é a soma igual a **40** (convertendo 0x28 para decimal).
- `& 1 == 0` testa se o primeiro dígito é **par**.
- `*param_1` é o conteúdo do ponteiro, ou seja, o primeiro caractere (igual a `param_1[0]`).
- `param_1[7] == *param_1` compara o último caractere com o primeiro.
- Os `else { uVar2 = 0 }` aninhados significam que **todas** as condições precisam ser verdadeiras.

Dica: renomear as variáveis no Ghidra (tecla `L`) deixa tudo muito mais legível: `param_1` vira `serial`, `local_10` vira `i`, `local_c` vira `soma`.

### 4. Montar um serial à mão

1. Escolha o primeiro dígito, que precisa ser par (0, 2, 4, 6 ou 8).
2. O último dígito é igual ao primeiro.
3. Os 6 dígitos do meio precisam somar `40 - 2 × primeiro`.
4. Distribua esse valor nos 6 dígitos, com no máximo 9 em cada um.

Exemplo com primeiro dígito `2`: sobram 36 para o meio, por exemplo `9, 9, 9, 9, 0, 0`, que gera o serial `29999002`.

### 5. Keygen em Python

```python
import random

def gerar_serial():
    primeiro = random.choice([0, 2, 4, 6, 8])      # regra: primeiro dígito par
    restante = 40 - 2 * primeiro                    # o último repete o primeiro
    meio = []
    for posicao in range(6):
        faltam = 5 - posicao                        # dígitos que ainda serão sorteados depois deste
        minimo = max(0, restante - 9 * faltam)      # o que os próximos não conseguem cobrir
        maximo = min(9, restante)
        digito = random.randint(minimo, maximo)
        meio.append(digito)
        restante -= digito
    return str(primeiro) + ''.join(map(str, meio)) + str(primeiro)

if __name__ == "__main__":
    for _ in range(5):
        print(gerar_serial())
```

O cuidado está no `minimo`: se os dígitos fossem sorteados livremente, a soma quase nunca fecharia em 40. Limitar cada sorteio ao que ainda cabe nos dígitos seguintes garante que o serial sempre seja válido. Como o serial é tratado como texto, ele pode começar com zero (por exemplo, `07727980`).

### 6. Método alternativo: depurador (x64dbg)

Coloque um breakpoint na chamada de `verificarSerial` e observe o valor devolvido em `EAX` depois dela: `0` significa serial recusado, `1` significa aceito. Dá para testar seriais e ver qual regra falha seguindo a função passo a passo.

### 7. Método alternativo: patching

O `if` do `main` depende só do retorno de `verificarSerial`. Inverter o salto condicional, ou fazer a função sempre devolver `1`, libera o acesso com qualquer serial.

---

## O que este desafio ensina

- Nem todo desafio tem uma resposta única: às vezes é preciso entender a **regra** e produzir uma entrada válida.
- A linha mais importante do `main` costuma ser a que liga a entrada do usuário a uma função e o `if` que usa o resultado.
- Decompiladores erram tipos: um `DAT_...` é o Ghidra dizendo que não tem certeza do que aquele endereço guarda, e dá para corrigir manualmente.
- Strings com acento (UTF-8) ou em UTF-16 podem não aparecer nas buscas de strings: a busca em memória, que usa bytes brutos, resolve.
- Renomear variáveis enquanto se entende o código é parte do fluxo de trabalho normal.
- Subtrair `0x30` de um caractere é o jeito padrão de converter um dígito ASCII em número.

## Como o desafio poderia ser mais difícil

- Misturar regras que dependem da posição de cada dígito, ou de relações entre dígitos específicos.
- Calcular um dígito verificador a partir dos outros (checksum).
- Ligar o serial a um nome de usuário (serial diferente para cada nome).
- Esconder a lógica com ofuscação ou compilar com otimização e sem símbolos (`-O2 -s`).
- Adicionar anti-debug simples.