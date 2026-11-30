# Análise do Challenge 7

> ⚠️ **SPOILER:** este arquivo contém a solução completa do desafio. Tente resolver sozinho antes de continuar.
>
> **Status:** análise da struct e do caminho de ataque concluída; patch na memória ainda não executado até o fechamento deste documento.

## Resumo

| Item | Detalhe |
|------|---------|
| Nível | 7 (ponteiro global + struct no heap) |
| Linguagem | C |
| Plataforma | Windows (compilado com MinGW-w64 / GCC) |
| Objetivo | Executar o comando `cofre`, restrito a usuários com `role == ROLE_ADMIN` |
| Ferramentas sugeridas | Ghidra, x64dbg |

---

## O que o código faz

1. Pede um nome ao usuário e cria uma struct `Usuario` alocada no **heap** (`malloc`), apontada por uma variável **global** (`atual`).
2. A struct é inicializada com `role = ROLE_COMUM` (0) sempre, não importa o nome digitado.
3. Entra em um loop de comandos: `ajuda`, `quem`, `sair` — e um comando **não listado na ajuda**, `cofre`.
4. O comando `cofre` só libera o acesso se `atual->role == ROLE_ADMIN` (1).

Trecho central:

```c
#define ROLE_COMUM 0
#define ROLE_ADMIN 1

typedef struct {
    char nome[TAMANHO_NOME]; /* offset 0x00 */
    int  id;                 /* offset 0x20 */
    int  role;                /* offset 0x24 */
} Usuario;

Usuario *atual;   /* ponteiro global, guardado em .bss */

void criarUsuario(const char *nome) {
    atual = (Usuario *)malloc(sizeof(Usuario));
    memset(atual, 0, sizeof(Usuario));
    strncpy(atual->nome, nome, TAMANHO_NOME - 1);
    atual->id = 1001;
    atual->role = ROLE_COMUM;
}

// no loop de comandos:
} else if (strcmp(entrada, "cofre") == 0) {
    if (atual->role == ROLE_ADMIN) {
        // acesso liberado
    }
    printf("Permissão negada.\n");
}
```

---

## Pontos fortes

**Do ponto de vista didático:**

- Primeiro desafio do repositório com **alocação dinâmica (heap)**, exigindo seguir um ponteiro em vez de editar uma variável direta — um passo a mais de indireção em relação aos desafios 5 e 6.
- Introduz o conceito de **struct com múltiplos campos e offsets**, reforçando leitura de deslocamento em bytes (já visto de forma mais simples nos offsets de string).
- O comando escondido (`cofre`, fora da lista de `ajuda`) ensina a procurar por `strcmp` adicionais no meio da lógica de comandos, não só pelos visíveis na interface.

**Do ponto de vista do código:**

- Usa `memset` para zerar a struct antes de preencher, evitando lixo de memória.
- Libera a memória (`free(atual)`) ao sair do programa.

## Pontos fracos

1. **O nível de acesso (`role`) fica em texto puro na memória**, sem nenhuma validação externa, assinatura ou criptografia.
2. **O ponteiro global `atual` é facilmente localizável** (seção `.bss`, referenciado tanto na criação quanto em todos os comandos).
3. **Não há nenhuma camada de ofuscação no offset do campo `role`**: é só somar `0x24` ao endereço do heap apontado por `atual`.
4. **A checagem de permissão é um único `if`** comparando um inteiro, sem nenhuma dependência de outros dados (como um hash ou assinatura) que tornasse o patch mais difícil.

---

## Solução passo a passo

### Passo 1 — Mapear a struct (análise estática, já concluída)

1. No Ghidra, abra `criarUsuario` decompilada e observe os acessos a `atual[offset]`:

   ```c
   atual = malloc(0x28);              // 0x28 = 40 bytes = sizeof(Usuario)
   memset(atual, 0, 0x28);
   strncpy(atual, param_1, 0x1f);      // offsets 0x00–0x1E: nome
   pcVar1[0x20] = -0x17;               // offsets 0x20–0x23: id (little-endian)
   pcVar1[0x21] = '\x03';
   pcVar1[0x22] = '\0';
   pcVar1[0x23] = '\0';
   pcVar1[0x24] = '\0';                // offsets 0x24–0x27: role
   pcVar1[0x25] = '\0';
   pcVar1[0x26] = '\0';
   pcVar1[0x27] = '\0';
   ```

2. Reconstrua os offsets:

   | Offset | Tamanho | Campo |
   |---|---|---|
   | `0x00` | 31 bytes + `\0` | `nome` |
   | `0x20` | 4 bytes | `id` (1001) |
   | `0x24` | 4 bytes | `role` (0 = comum) |

   O comando `quem` confirma esses valores em tempo de execução (`Nome: ... | ID: 1001 | Nível: comum`).

3. Localize a variável global `atual` na seção `.bss` do Ghidra — aparece como `undefined8` (8 bytes, um ponteiro), sem valor inicial definido (por isso `.bss`, e não `.data`: ela só recebe um endereço real depois do `malloc`).

### Passo 2 — Seguir o ponteiro até o heap (análise dinâmica)

1. Abra o `.exe` no x64dbg e rode (F9).
2. Digite um nome qualquer no console para disparar o `malloc` e popular `atual`.
3. Calcule o offset de `atual` em relação à base do Ghidra (`endereço_ghidra - 0x140000000`).
4. No painel de Dump do x64dbg, vá até `nome_do_exe+offset_de_atual`. Os 8 bytes lidos ali (em little-endian) são o **endereço real no heap** onde está a struct.
5. Some `0x24` a esse endereço do heap — esse é o endereço do campo `role`.
6. Vá até `endereço_heap + 0x24` no Dump e edite o byte de `00` para `01`.
7. Digite `cofre` no console: o acesso deve ser liberado.

### Alternativa — Patch de instrução (verificação de permissão)

Em vez de editar o dado no heap (que precisa ser refeito a cada execução, já que o heap muda de endereço), é possível localizar e neutralizar a própria comparação:

```asm
cmp dword ptr [rax+0x24], 1   ; compara role com ROLE_ADMIN
jne permissao_negada           ; pula se for diferente
```

Substituindo o `jne` por `nop nop` (ou invertendo a condição), o comando `cofre` passa a aceitar qualquer usuário, independente do valor real de `role`.

---

## O que este desafio ensina

- Uma variável **global que é um ponteiro** não guarda o dado em si, só o **endereço** de onde ele está. É preciso **dereferenciar** (seguir o ponteiro) até a região de memória real — nesse caso, o heap.
- O heap, ao contrário das seções `.data`/`.bss`, tem endereço **diferente a cada execução** (depende de quando e quantas alocações já ocorreram), então o endereço não pode ser fixado de antemão: é preciso sempre seguir o ponteiro global primeiro.
- Structs em C viram, no binário, apenas **deslocamentos (offsets) em bytes** a partir do endereço base — entender o layout da struct é o mesmo processo de "ler offsets" já praticado nas strings dos desafios anteriores, só que aplicado a dados estruturados.
- Comandos "escondidos" em sistemas de linha de comando costumam aparecer como mais um `strcmp` no meio do roteamento de comandos, não necessariamente em um lugar especial do código.

## Como o desafio poderia ser mais difícil

- Validar o `role` com um hash ou checksum que dependa de outros campos da struct, detectando alteração direta do valor.
- Re-ler o nível de acesso de uma fonte externa (arquivo, registro, outro processo) a cada comando sensível, em vez de confiar só no valor em memória.
- Ofuscar o ponteiro global (por exemplo, armazenando `atual XOR chave` em vez do endereço puro).
- Mover a checagem de permissão para outro processo (como no Challenge 10), eliminando a possibilidade de patch local.