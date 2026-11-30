# Análise do Challenge 10

> ⚠️ **SPOILER:** este arquivo contém a solução completa do desafio. Tente resolver sozinho antes de continuar.
>
> **Regra do desafio:** a pasta `NAOACESSE/` simula um servidor fora do alcance do atacante. Não leia `miniservidor.c`, não abra `miniservidor.exe` em um depurador e não o trate como um crackme comum — toda a análise abaixo usa apenas o que é observável através do `login.exe` e da comunicação pelo pipe.

## Resumo

| Item | Detalhe |
|------|---------|
| Nível | 10 (validação remota, dois processos) |
| Linguagem | C (Windows API: named pipes) |
| Plataforma | Windows |
| Objetivo | Obter acesso, sabendo que **quem valida é outro processo**, não o `login.exe` |
| Ferramentas sugeridas | Ghidra (só em `login.exe`), script de automação (Python, por exemplo) |

---

## O que o código faz

1. `login.exe` pede usuário e um **PIN de 4 dígitos**.
2. Monta um `Pedido` (struct fixa: 32 bytes de usuário + 16 bytes de senha) e conecta via **named pipe** (`\\.\pipe\miniservidor`) a um processo separado, o `miniservidor.exe`.
3. Envia o `Pedido` e lê de volta uma `Resposta` (um inteiro `ok` + um campo `selo`, só preenchido quando `ok == 1`).
4. `login.exe` só exibe o `selo` e a mensagem de sucesso se `resposta.ok` for verdadeiro — **ele não decide nada, só repassa a decisão de outro processo**.

Trecho central:

```c
typedef struct {
    char usuario[32];
    char senha[16];
} Pedido;

typedef struct {
    int  ok;
    char selo[256];
} Resposta;

// conecta no pipe, escreve o Pedido, lê a Resposta
WriteFile(pipe, pedido, sizeof(Pedido), &escritos, NULL);
ReadFile(pipe, resposta, sizeof(Resposta), &lidos, NULL);

if (resposta.ok) {
    printf("\n%s\n\n", resposta.selo);
    printf("Acesso Liberado!\n");
}
```

---

## Pontos fortes

**Do ponto de vista didático:**

- Primeiro (e único, no repositório) desafio com **dois processos**, introduzindo o conceito de que a lógica sensível pode estar **fora do binário que você consegue analisar**. É uma situação muito próxima de aplicações reais: um app cliente nunca deveria ser a autoridade final sobre autenticação — quem decide é o servidor.
- Mostra, na prática, **por que patchar o cliente não é suficiente**: dá pra fazer `login.exe` sempre imprimir "Acesso Liberado!", mas o `selo` (prova de que o acesso foi realmente concedido pelo servidor) nunca aparece, porque ele só existe na resposta real do miniservidor — o patch produz uma vitória falsa, visualmente incompleta.
- Reforça a diferença entre **manipular um programa** (patch/engenharia reversa clássica) e **atacar um protocolo/API** (testar entradas através do canal legítimo), uma mudança de categoria de ataque.
- O PIN de **4 dígitos** (`0000`–`9999`, 10.000 possibilidades) é um espaço de busca pequeno o suficiente para automatizar de ponta a ponta em segundos, mas grande o bastante para tornar inviável "adivinhar" manualmente — ensinando quando força bruta é a ferramenta certa (ao contrário do Challenge 4, onde o espaço era grande demais).

**Do ponto de vista do código:**

- Usa `memset` para zerar as structs antes de preencher, evitando lixo de memória vazando no pipe.
- Trata o caso de pipe ocupado (`ERROR_PIPE_BUSY`) esperando a vez com `WaitNamedPipeA`, em vez de falhar imediatamente.

## Pontos fracos

1. **Não há limite de tentativas nem atraso entre elas** no protocolo observável via `login.exe`: é possível enviar pedidos repetidamente sem bloqueio, viabilizando força bruta no PIN.
2. **O PIN tem só 4 dígitos numéricos**: um espaço de busca de apenas 10.000 combinações, trivial de esgotar via automação.
3. **O protocolo é simples e não autenticado em nível de transporte**: qualquer processo capaz de abrir o named pipe (respeitando o formato do `Pedido`) pode se comunicar diretamente com o miniservidor, sem precisar passar pelo `login.exe`.
4. **O cliente (`login.exe`) não teria como ser "consertado" para enganar o servidor**: qualquer patch nele afeta só a exibição local, nunca a resposta de rede — reforçando que esse tipo de validação é mais robusto contra patch local do que os desafios anteriores.

---

## Solução passo a passo

### Por que patch no `login.exe` não resolve

É possível, com as mesmas técnicas dos desafios 1–9, fazer `login.exe` pular a checagem de `resposta.ok` e sempre imprimir `"Acesso Liberado!"`. Mas:

- O `selo` (a prova visual de sucesso, um ASCII art) **nunca é preenchido**, porque ele só vem no campo `resposta.selo` quando o miniservidor de fato concede acesso.
- Isso cumpre a regra do desafio: a pasta `NAOACESSE/` de fato simula um servidor fora de alcance, e o patch local não produz o selo real — só uma vitória incompleta/falsa.

### Solução completa: automatizar tentativas pelo canal legítimo

A única informação necessária, observável no próprio `login.c`, é o **formato exato do protocolo**:

```c
#define PIPE_NOME "\\\\.\\pipe\\miniservidor"

typedef struct {
    char usuario[32];
    char senha[16];
} Pedido;              // 48 bytes, sem padding (mas repare que NÃO há #pragma pack aqui —
                        // confirme o tamanho real da struct compilada antes de montar o pedido)

typedef struct {
    int  ok;
    char selo[256];
} Resposta;             // 260 bytes
```

Passos:

1. **Rode o `miniservidor.exe`** (ele precisa estar ativo para o pipe existir — a regra do desafio permite rodá-lo, só não abrir ele num depurador nem ler seu código-fonte).
2. Escreva um script que:
   - Conecta no pipe `\\.\pipe\miniservidor` (em Python, por exemplo, usando `win32file` do pacote `pywin32`, ou diretamente via `ctypes` chamando `CreateFileA`/`WriteFile`/`ReadFile`).
   - Para cada PIN de `"0000"` a `"9999"`, monta um `Pedido` com um usuário fixo (ou testando alguns usuários plausíveis) e aquele PIN.
   - Envia o pedido, lê a resposta, e verifica o campo `ok`.
   - Para no primeiro PIN que retornar `ok == 1`, e exibe o `selo` recebido como prova.
3. Como o pipe atende um cliente por vez, o script deve abrir e fechar uma conexão por tentativa (do jeito que o próprio `login.exe` faz), respeitando o fluxo do protocolo.

Esboço em Python (usando `pywin32`):

```python
import win32file
import struct

PIPE = r"\\.\pipe\miniservidor"

def tentar(usuario: str, pin: str) -> tuple[bool, str]:
    pedido = usuario.encode().ljust(32, b"\x00") + pin.encode().ljust(16, b"\x00")

    handle = win32file.CreateFile(
        PIPE,
        win32file.GENERIC_READ | win32file.GENERIC_WRITE,
        0, None, win32file.OPEN_EXISTING, 0, None
    )

    win32file.WriteFile(handle, pedido)
    _, resposta = win32file.ReadFile(handle, 260)   # sizeof(Resposta)
    win32file.CloseHandle(handle)

    ok = struct.unpack("<i", resposta[:4])[0]
    selo = resposta[4:].split(b"\x00")[0].decode(errors="ignore")
    return bool(ok), selo

for pin in (f"{i:04d}" for i in range(10000)):
    ok, selo = tentar("admin", pin)
    if ok:
        print(f"PIN encontrado: {pin}")
        print(selo)
        break
```

(o nome de usuário exato e o tamanho real de cada campo devem ser conferidos observando o comportamento do `login.exe` e, se necessário, o tamanho de `Pedido`/`Resposta` vistos no próprio `login.c` fornecido — sem tocar no miniservidor)

---

## O que este desafio ensina

- **A fronteira de confiança muda** quando a validação sai do processo local: patchar o cliente só altera o que o cliente *mostra*, nunca o que o servidor *decide*. É o mesmo princípio de por que, em aplicações reais, validações críticas (senha, permissão, pagamento) devem acontecer no servidor, nunca só no cliente.
- **Protocolos observáveis podem ser atacados sem nunca ver o código do outro lado**: basta conhecer o formato das mensagens (algo o próprio cliente revela) para construir um atacante independente — o mesmo princípio por trás de testes de APIs REST, só que aqui usando named pipes do Windows.
- A decisão entre **engenharia reversa de binário** e **automação de protocolo/força bruta de rede** depende de onde a lógica sensível realmente está — nos desafios 1–9, estava sempre no binário analisável; aqui, está deliberadamente fora dele.
- Espaços de busca pequenos (como um PIN de 4 dígitos) tornam **força bruta pela via legítima** (muitas tentativas através da interface real) uma estratégia válida e até preferencial sobre tentar quebrar criptografia ou lógica — desde que não haja limite de tentativas ou atraso implementado (rate limiting), que é exatamente a lacuna de segurança que este desafio demonstra.

## Como o desafio poderia ser mais difícil

- Implementar um limite de tentativas e atraso crescente no miniservidor (rate limiting), tornando a força bruta do PIN impraticável em tempo razoável.
- Aumentar o PIN para mais dígitos, ou exigir uma combinação usuário+senha mais complexa.
- Adicionar autenticação do canal (TLS, assinatura de mensagens), impedindo que um cliente diferente do `login.exe` original converse com o miniservidor.
- Implementar bloqueio temporário ou permanente de conta após tentativas repetidas (como no Challenge 5, mas agora do lado do servidor, não sujeito a patch local).