# Análise do Challenge 6

> ⚠️ **SPOILER:** este arquivo contém a solução completa do desafio. Tente resolver sozinho antes de continuar.

## Resumo

| Item | Detalhe |
|------|---------|
| Nível | 6 (gerador pseudoaleatório previsível) |
| Linguagem | C |
| Plataforma | Windows (compilado com MinGW-w64 / GCC) |
| Objetivo | Conseguir o JACKPOT (3 símbolos iguais) para liberar o acesso |
| Ferramentas sugeridas | Ghidra, x64dbg, calculadora/script para o LCG |

---

## O que o código faz

1. Semeia um gerador pseudoaleatório próprio (`estado`) com o horário atual: `estado = (uint32_t)time(NULL);`
2. Dá `FICHAS_INICIAIS` (5) fichas ao jogador.
3. A cada ENTER, gasta 1 ficha e sorteia 3 "rolos" chamando `sortearRolo()` três vezes.
4. Cada rolo é um índice de `0` a `5` dentro do array `simbolos[]` (CEREJA, LIMAO, SINO, ESTRELA, DIAMANTE, SETE).
5. Se os três índices forem iguais, é JACKPOT e o acesso é liberado.
6. Se as fichas acabarem antes disso, o jogo termina.

Trecho central — o gerador congruencial linear (LCG):

```c
uint32_t estado = 0;

uint32_t proximoAleatorio(void) {
    estado = estado * 1664525u + 1013904223u;   // A = 1664525, C = 1013904223
    return estado;
}

int sortearRolo(void) {
    return (int)((proximoAleatorio() >> 16) % NUM_SIMBOLOS);
}
```

E a semente:

```c
estado = (uint32_t)time(NULL);
```

---

## Pontos fortes

**Do ponto de vista didático:**

- Primeiro desafio do repositório com um **gerador de números "aleatórios" implementado do zero**, revelando que "aleatório" em software quase sempre significa "determinístico a partir de uma semente".
- Reaproveita e aprofunda as duas técnicas de patch dos desafios anteriores (dado e instrução), agora aplicadas a um contador de recurso (fichas) em vez de uma senha.
- Boa introdução a conceitos de probabilidade (combinações vs. exponenciais) ao comparar a chance de vitória do jogo com cenários do mundo real.

**Do ponto de vista do código:**

- Os valores do LCG (`1664525`, `1013904223`) são constantes conhecidas (Numerical Recipes), o que torna o gerador reconhecível até sem ver o código-fonte.
- O jogo é limitado por fichas, impedindo brute-force infinito sem intervenção.

## Pontos fracos

1. **A semente vem de `time(NULL)`**, que só muda a cada segundo — rodando o programa duas vezes no mesmo segundo, a sequência de símbolos é idêntica.
2. **O LCG é público e sem nenhuma proteção criptográfica**: conhecendo `A`, `C` e o `estado` atual, qualquer um reproduz exatamente a sequência de símbolos seguinte.
3. **O espaço de combinações é pequeno** (6 símbolos, 3 rolos): a chance de vitória por giro é de 1/36, tornando brute-force (girar repetidamente) viável mesmo sem entender o LCG.
4. **O contador de fichas é uma variável global simples**, sem validação — vulnerável ao mesmo tipo de patch do Challenge 5.

---

## Solução passo a passo

### Método 1: brute-force com fichas infinitas (mais simples, didático)

1. No Ghidra, localize a variável global de fichas (`DAT_<endereço>`, inicializada com `5`).
2. Abra o `.exe` no x64dbg, rode, e vá até o endereço real (`nome_do_exe+offset`, considerando o ASLR).
3. **Patch de dado**: edite o valor inicial de fichas para um número alto (ex: `0xFF`). Isso só adia o problema, o contador continua decrementando.
4. **Patch de instrução (mais robusto)**: localize a instrução `fichas--` (em assembly, `SUB eax, 1` seguido de um `MOV` gravando de volta na memória) e substitua por `NOP`. O contador nunca mais muda, e o jogador pode girar indefinidamente até sair o jackpot por sorte (esperado estatisticamente em torno de 36 giros).

### Método 2: previsão do LCG (solução "de conhecimento", sem depender de sorte)

1. Identifique a fórmula do LCG e a semente (`time(NULL)`) no código decompilado.
2. Escreva um pequeno script que:
   - Recebe o horário aproximado de execução (em segundos, igual ao `time()` do C).
   - Roda a mesma fórmula: `estado = (estado * 1664525 + 1013904223) % 2^32`.
   - Para cada rolo, calcula `(estado >> 16) % 6` e mapeia para o símbolo correspondente.
3. Como o programa chama `sortearRolo()` três vezes por giro, o script roda o LCG três vezes e compara os três resultados.
4. Rodando o script com o segundo exato em que o `.exe` é iniciado, é possível prever os símbolos de cada giro **antes mesmo de apertar ENTER**, e repetir giros (ou simplesmente esperar o segundo certo) até cair num giro vencedor previsto.

Exemplo de script (Python):

```python
def lcg_next(estado):
    return (estado * 1664525 + 1013904223) & 0xFFFFFFFF

def sortear(estado):
    estado = lcg_next(estado)
    return estado, (estado >> 16) % 6

simbolos = ["CEREJA", "LIMAO", "SINO", "ESTRELA", "DIAMANTE", "SETE"]

seed = ...  # valor de time(NULL) no instante em que o programa rodou
estado = seed
for giro in range(5):
    r = []
    for _ in range(3):
        estado, s = sortear(estado)
        r.append(simbolos[s])
    print(f"Giro {giro+1}: {r}")
```

---

## O que este desafio ensina

- Um gerador pseudoaleatório **não é imprevisível por definição** — ele é determinístico; a "aleatoriedade" vem inteiramente da semente. Se a semente é previsível (como `time(NULL)`), toda a sequência é previsível.
- Geradores como o LCG são adequados para simulações e jogos casuais, mas **nunca para segurança** (senhas, tokens, loteria real) — para isso existem os CSPRNGs (geradores criptograficamente seguros), que usam fontes de entropia real e são resistentes mesmo quando o algoritmo é conhecido.
- A diferença entre **combinação** (cresce rápido, mas de forma polinomial/finita) e **exponencial** (cresce muito mais rápido) explica por que alguns espaços de busca são inviáveis por força bruta e outros não — um ponto chave para avaliar se vale a pena prever o algoritmo ou simplesmente tentar repetidamente.
- Reforça a diferença entre as duas categorias de patch já vistas no Challenge 5: alterar um **valor** (temporário) vs. alterar uma **instrução** (permanente para aquela execução).

## Como o desafio poderia ser mais difícil

- Semear o gerador com uma fonte menos previsível (contador de alta resolução, múltiplas fontes combinadas).
- Aumentar o número de símbolos ou de rolos, reduzindo a viabilidade do brute-force por sorte.
- Usar um gerador criptográfico (ex: baseado em AES ou ChaCha) em vez de um LCG simples.
- Validar o resultado do giro em um servidor separado (como no Challenge 10), impedindo que o cliente preveja ou manipule o sorteio.