# Análise do Challenge 5

> ⚠️ **SPOILER:** este arquivo contém a solução completa do desafio. Tente resolver sozinho antes de continuar.

## Resumo

| Item | Detalhe |
|------|---------|
| Nível | 5 (estado em memória) |
| Linguagem | C |
| Plataforma | Windows (compilado com MinGW-w64 / GCC) |
| Objetivo | Descobrir a senha e/ou reverter o bloqueio permanente do terminal |
| Ferramentas sugeridas | Ghidra, x64dbg |

---

## O que o código faz

1. Imprime uma mensagem de boas-vindas e avisa que há `MAX_TENTATIVAS` (3) tentativas.
2. Entra em um loop infinito pedindo a senha com `fgets`.
3. Remove o `\r\n` do final do texto digitado (`strcspn`).
4. Se a flag global `bloqueado` já estiver ativa, **nem chega a comparar a senha**: só imprime `"TERMINAL BLOQUEADO!"` e volta ao início do loop.
5. Caso contrário, compara o texto com a senha guardada (`strcmp`).
6. Se for igual: libera o acesso.
7. Se for diferente: incrementa o contador global `tentativas`. Ao atingir `MAX_TENTATIVAS`, ativa `bloqueado = 1` — e esse estado não é mais revertido pelo programa.

Trecho central:

```c
const char *chaveUltraSecreta = "calcaerguida";
int tentativas = 0;
int bloqueado = 0;

if (bloqueado) {
    printf("TERMINAL BLOQUEADO!\n");
    continue;
}

if (strcmp(suaSenha, chaveUltraSecreta) == 0) {
    // acesso liberado
}

tentativas++;
if (tentativas >= MAX_TENTATIVAS) {
    bloqueado = 1;
}
```

---

## Pontos fortes

**Do ponto de vista didático:**

- Introduz o conceito de **estado global persistente** (`tentativas`, `bloqueado`), diferente dos desafios anteriores, que não guardavam nada entre as tentativas.
- O bloqueio é **definitivo dentro da execução**: uma vez ativado, não existe caminho no código que volte a `bloqueado = 0`. Isso obriga quem ataca a intervir de fora (memória ou patch), não só a achar a senha certa.
- Separa claramente duas variáveis com papéis diferentes (contador vs. flag), um padrão comum em sistemas reais de tentativas de login.

**Do ponto de vista do código:**

- Usa `fgets` com tamanho limitado.
- Remove corretamente o terminador de linha antes de comparar.
- Trata o fim do input (Ctrl+Z/Ctrl+D) sem loop infinito.

## Pontos fracos

1. **A senha ainda está em texto puro** no executável (mesma fraqueza do Challenge 1).
2. **O estado de bloqueio é só uma variável `int` na seção `.data`**, sem nenhuma proteção — qualquer um com acesso à memória do processo pode lê-la e escrevê-la.
3. **O contador e a flag não têm nenhuma dependência criptográfica** entre si: zerar `tentativas` ou `bloqueado` direto na memória é suficiente, não é preciso entender a lógica do programa a fundo.
4. **O decremento/incremento do contador é uma única instrução de soma em registrador**, fácil de neutralizar com um patch de poucos bytes (`NOP`).

---

## Solução passo a passo

### Parte 1 — Encontrar a senha (análise estática)

1. Abra o `.exe` no Ghidra.
2. Em **Defined Strings**, localize a string de erro ou a mensagem de prompt (`"Digite a Senha: "`).
3. Siga a XREF até o `main`. No fluxo, antes da comparação, há:

   ```c
   iVar1 = strcmp(local_88, PTR_.rdata_140009000);
   ```

4. Dê duplo clique em `PTR_.rdata_140009000` (é um ponteiro, não a string diretamente):

   ```
   140009000   addr   .rdata   = "calcaerguida"
   ```

5. A senha é **`calcaerguida`**. Usando ela na primeira tentativa, o acesso é liberado sem nunca disparar o bloqueio.

### Parte 2 — Reverter o bloqueio já ativo (análise dinâmica)

Se o bloqueio já foi disparado (3 tentativas erradas), a senha certa **não é mais aceita**, porque o `if (bloqueado)` intercepta antes do `strcmp`. É preciso atuar na memória do processo em execução:

1. Localize as variáveis globais `tentativas` e `bloqueado` no Ghidra (aparecem como `DAT_<endereço>` na seção `.data`, referenciadas no `main`).
2. Calcule o offset de cada uma em relação à base do módulo (`endereço_ghidra - 0x140000000`).
3. Abra o `.exe` no x64dbg, deixe rodar (ele vai usar um endereço base diferente por causa do ASLR).
4. Vá até o endereço real com `nome_do_exe+offset` na caixa de **Go to Expression**, no painel de Dump.
5. Edite o valor de `bloqueado` de volta para `0` (ou zere `tentativas` antes de ele chegar a 3).

### Parte 3 — Patch permanente de instrução

Em vez de editar o valor pontualmente, é possível impedir que o contador suba:

1. No Ghidra, localize a instrução equivalente a `tentativas++` — no assembly, algo como `ADD dword ptr [...], 1` ou um `MOV` seguido de `ADD`/`SUB` em registrador.
2. No x64dbg, navegue até o endereço correspondente (`nome_do_exe+offset`).
3. Selecione a instrução e substitua os bytes por `NOP` (`0x90`) — Binary → Fill with NOPs.
4. O contador nunca mais é incrementado, então `bloqueado` nunca chega a ser ativado, não importa quantas senhas erradas sejam digitadas.

---

## O que este desafio ensina

- Variáveis **globais** (sem `local_` no nome, declaradas fora de qualquer função) costumam representar **estado persistente** — contadores, flags, configurações — e são os alvos mais diretos de patch de memória.
- Um bloqueio implementado só como uma variável sem nenhuma validação externa (arquivo, rede, criptografia) é **trivialmente reversível** em tempo de execução.
- Existe uma diferença importante entre as duas técnicas de ataque:
  - **Editar o valor pontualmente**: resolve o problema "agora", mas o programa continua se comportando normalmente depois (o contador volta a subir).
  - **Patch de instrução (NOP)**: muda o **comportamento** do programa para sempre durante aquela execução — mais robusto, mas exige identificar a instrução exata.
- O Address Space Layout Randomization (ASLR) muda a base do executável a cada execução; por isso, ferramentas como o x64dbg permitem endereçar por `nome_do_módulo+offset` em vez de endereço absoluto.

## Como o desafio poderia ser mais difícil

- Derivar o estado de bloqueio de algo armazenado fora do processo (arquivo, registro do Windows), exigindo mais que um patch de memória.
- Usar uma variável criptografada ou somada a um valor de checagem (canary), detectando alteração direta.
- Re-verificar a flag de bloqueio em múltiplos pontos do código (não só um `if`), dificultando o patch de instrução único.
- Adicionar checagem de integridade do próprio código (hash das instruções), detectando o `NOP` inserido.