# Análise do Challenge 1

> ⚠️ **SPOILER:** este arquivo contém a solução completa do desafio. Tente resolver sozinho antes de continuar.

## Resumo

| Item | Detalhe |
|------|---------|
| Nível | 1 (iniciante) |
| Linguagem | C |
| Plataforma | Windows (compilado com MinGW-w64 / GCC) |
| Objetivo | Descobrir a senha que libera o acesso |
| Ferramentas sugeridas | Ghidra, `strings`, x64dbg |

---

## O que o código faz

1. Imprime uma mensagem de boas-vindas.
2. Entra em um loop infinito pedindo a senha com `fgets`.
3. Remove o `\n` do final do texto digitado.
4. Compara o texto com a senha guardada no programa usando `strcmp`.
5. Se for igual: limpa a tela, mostra **"Acesso Liberado!"**, espera 2 segundos e encerra.
6. Se for diferente: mostra **"Senha incorreta! Tente novamente."** e volta a pedir a senha.
7. Se o input for fechado (Ctrl+Z / Ctrl+D), o programa encerra para não ficar em loop infinito.

Trecho central do código:

```c
const char *chaveUltraSecreta = "calcaerguida";

// ...
if (strcmp(suaSenha, chaveUltraSecreta) == 0) {
    // acesso liberado
}
```

---

## Pontos fortes

**Do ponto de vista didático:**

- Código simples e linear, fácil de acompanhar no disassembler.
- Mensagens de erro e de sucesso visíveis, que servem de âncora para começar a análise.
- Usa `strcmp`, uma função padrão e fácil de reconhecer.

**Do ponto de vista do código:**

- Usa `fgets` com tamanho limitado em vez de `scanf` sem limite, o que evita estouro de buffer.
- Trata o fim do input, evitando loop infinito.

## Pontos fracos

Como é um desafio de nível 1, os pontos fracos são propositais:

1. **A senha fica em texto puro** na seção `.rdata` do executável e aparece até com o comando `strings`.
2. **A comparação é direta**, feita com `strcmp`, e os argumentos são fáceis de ler.
3. **A mensagem de erro leva direto à verificação**: seguindo a referência da string, chega-se ao `if` que decide o acesso.
4. **Não há limite de tentativas**, então dá para tentar senhas à vontade.
5. **A decisão fica em um único salto condicional**, o que permite alterar o programa (patching) sem descobrir a senha.

---

## Solução passo a passo

### Método 1: `strings` (o mais rápido)

```bash
strings challenge1.exe | grep -i calca
```

Ou, no PowerShell:

```powershell
strings challenge1.exe | Select-String calca
```

Como a senha está em texto puro, ela aparece na saída. Se você não sabe o que procurar, rode `strings challenge1.exe` e leia a lista: a senha vai estar perto das mensagens do programa.

### Método 2: Ghidra (o caminho de engenharia reversa)

1. Abra o `challenge1.exe` no Ghidra e deixe fazer a análise automática.
2. Vá em **Window → Defined Strings** e procure por **"Senha incorreta! Tente novamente."**
3. Dê duplo clique na string e siga a referência (**XREF**) até a função `main`.
4. No decompilador, repare no laço de verificação:

   ```c
   iVar1 = strcmp(local_88, PTR_.rdata_140009000);
   if (iVar1 == 0) break;
   puts("Senha incorreta! Tente novamente.");
   ```

   O `strcmp` compara o que você digitou (`local_88`) com o segundo argumento.
5. Dê duplo clique em `PTR_.rdata_140009000`. Ele é um **ponteiro**, e o Ghidra mostra para onde ele aponta:

   ```
   140009000   addr   .rdata   = "calcaerguida"
   ```

6. A senha é **`calcaerguida`**.

### Método 3: depurador (x64dbg)

1. Abra o `challenge1.exe` no x64dbg.
2. Coloque um breakpoint em `strcmp` (clique direito → Search for → Current Module → Intermodular calls).
3. Execute, digite qualquer senha e, quando o breakpoint parar, olhe os dois argumentos (em `rcx` e `rdx` no x64). Um é o que você digitou, o outro é a senha.

### Método 4: patching (sem descobrir a senha)

No assembly, o `if` se resume a isto:

```
call strcmp
test eax, eax     ; o strcmp devolveu 0?
jne  senha_errada ; se não for 0, pula para a mensagem de erro
```

Se você inverter o salto condicional (`jne` para `je`) ou trocá-lo por `nop`, o programa libera o acesso **com qualquer senha**.

---

## O que este desafio ensina

- O `if` não faz a comparação: ele só olha o **resultado** de uma chamada anterior. A senha está nos argumentos do `strcmp`, não no `if`.
- O `strcmp` devolve `0` quando as strings são iguais, e outro valor quando são diferentes.
- A string não fica "dentro" do código. Ela fica em uma seção de dados (`.rdata`) e o código só carrega o endereço dela.
- Mensagens de erro e de sucesso são ótimos pontos de partida para encontrar a lógica de verificação.

## Como o desafio poderia ser mais difícil

Cada ideia abaixo muda uma coisa de cada vez:

- Guardar a senha **ofuscada** (por exemplo, XOR com uma chave) e decodificar em tempo de execução.
- Comparar a senha **caractere por caractere**, em vez de usar `strcmp`.
- Gerar a senha a partir de um **cálculo** (serial com checksum).
- Adicionar **anti-debug** simples.
- Compilar com otimização e sem símbolos (`-O2 -s`).