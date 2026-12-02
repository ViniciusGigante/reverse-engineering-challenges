# Arquitetura do repositório `desafios-cracking`

> Este documento não é um guia de uso do repositório (isso é papel do `README.MD` e do `DESAFIOS.md`). Ele existe para registrar **as decisões de estrutura e o raciocínio por trás delas**, para que qualquer pessoa — ou qualquer LLM assistindo na criação de novos desafios — consiga manter a mesma lógica sem precisar reconstruí-la do zero a cada conversa.
>
> Se você é um LLM lendo isto pela primeira vez: trate este arquivo como a fonte de verdade sobre *como pensar* a respeito do repositório, antes de criar, renomear ou mover qualquer coisa.

---

## 1. Premissa do projeto

O autor é um aprendiz de engenharia reversa que está construindo seus próprios crackmes para treinar, propositalmente mais simples que os encontrados em bancos públicos (como o Crackmes.one). A motivação declarada é preencher uma lacuna: a maioria dos desafios públicos já assume anti-debugging, anti-patching e lógica avançada, o que afasta quem está começando do zero absoluto.

Duas coisas derivam diretamente dessa premissa, e **nenhuma mudança de estrutura deve contradizê-las**:

1. **Progressão é mais importante que dificuldade isolada.** Um desafio só vale a pena existir se ensinar algo que o anterior não ensinou.
2. **Cada desafio precisa ser compreensível depois de resolvido.** Por isso todo `.c` é compilado sem otimização (`-O0`) — o objetivo é que o código decompilado se pareça o máximo possível com o código-fonte original, preservando nomes de fluxo e variáveis locais reconhecíveis. Otimização agressiva (`-O2`, `-s`) é uma técnica válida para desafios *futuros e avançados*, nunca para a trilha introdutória.

---

## 2. A decisão central: trilhas por **mecanismo de proteção**, não por tipo de programa

A ideia original era organizar por "tipo de programa" (ex: minigames, ferramentas, sistemas com papéis). Essa ideia foi descartada em favor de organizar por **o que está sendo protegido e como** — porque é esse o eixo que realmente ensina uma habilidade transferível. "Tipo de programa" vira só o disfarce/tema de um desafio dentro de uma trilha, não a trilha em si.

Foram considerados três eixos possíveis antes de decidir:

| Eixo | O que descreve | Por que não virou o critério principal |
|---|---|---|
| Mecanismo de proteção | O que o programa usa pra se defender (comparação direta, hash, estado em memória, RNG, arquivo/protocolo, integridade do binário) | **Escolhido.** É o que determina qual *técnica de ataque* a pessoa precisa aprender. |
| Tipo de programa | O disfarce (jogo, conversor, painel admin, sistema cliente-servidor) | Vira o "tema" de um desafio dentro de uma trilha, não a trilha em si — senão a mesma técnica (ex: patch de estado) se repete em trilhas diferentes sem ensinar nada novo. |
| Técnica de ataque | O que a pessoa precisa fazer (análise estática, patch de dado, patch de instrução, keygen, engenharia de formato, força bruta via protocolo) | Aparece **dentro** de cada desafio como parte da solução, não é uma trilha — a mesma trilha de mecanismo normalmente usa 2-3 técnicas diferentes dependendo da abordagem escolhida (ver os `analise.md`, que sempre trazem "método recomendado" + alternativas). |

---

## 3. Estrutura de diretórios

```
desafios-cracking/
├── inicio/                 ← trilha introdutória (os 10 desafios originais, intocados)
│   ├── challenge1/ ... challenge10/
├── credenciais/            ← trilha 2 em diante (nomes definitivos na seção 4)
├── estado-e-sessao/
├── aleatoriedade/
├── arquivos-e-protocolos/
├── integridade-binario/    ← trilha ainda vazia, ver seção 4.5
├── README.MD
├── ARQUITETURA.md          ← este arquivo
└── DESAFIOS.md             ← índice narrativo de todos os desafios, por trilha
```

### Por que `inicio/` existe como trilha isolada, em vez de distribuir os 10 desafios nas trilhas novas

Os 10 desafios de `inicio/` **misturam, propositalmente, vários mecanismos diferentes em sequência numérica crescente** (challenge 1 = credencial em texto puro, challenge 5 = estado em memória, challenge 6 = aleatoriedade, challenge 8 = arquivo, challenge 10 = protocolo). Isso é correto *para uma trilha introdutória*, cujo objetivo é dar um gostinho de cada categoria antes da pessoa escolher onde se aprofundar. Mas é incorreto como critério de organização permanente, porque esconde a relação entre desafios do mesmo mecanismo (ex: challenge 5 e challenge 7 são ambos "estado em memória", mas estão a dois números de distância, sem nenhuma indicação disso).

**Regra:** os 10 diretórios de `inicio/` nunca são renomeados, movidos de lugar ou re-sequenciados. Eles são a prova de conceito de que a progressão de dificuldade 1→10 funciona, e servem de referência de calibração de dificuldade para a primeira entrada de cada trilha nova (ver seção 5).

---

## 4. As trilhas definidas e o raciocínio de cada uma

A primeira tentativa de nomear trilhas (ex.: separar "comparação direta" de "ofuscação de segredo" em categorias distintas) foi corrigida: ambas são, na prática, a mesma coisa do ponto de vista de quem ataca — **um segredo que o usuário precisa fornecer**, independente de estar em texto puro, ofuscado por XOR, derivado por uma fórmula ou verificado por hash. A granularidade certa consolida pelo **objeto protegido**, não pelo detalhe de implementação.

### 4.1 `credenciais/` — "o que eu preciso saber pra entrar?"

Cobre qualquer desafio cujo núcleo seja: o usuário fornece algo (senha, serial, PIN, nome+código) e o programa decide se está certo. Dentro dessa trilha cabem como técnicas variadas: comparação direta (`strcmp`), ofuscação reversível (XOR, substituição), validação por fórmula/regras, validação por hash (não reversível), geração determinística a partir de uma chave (keygen).

Equivalentes em `inicio/`: challenges 1, 2, 3, 4, 9.

### 4.2 `estado-e-sessao/` — "o que o programa está lembrando sobre mim agora?"

Cobre qualquer desafio em que a resposta não depende só da entrada atual, mas de **algo que o programa guarda durante a execução**: contadores de tentativa, flags de bloqueio, nível de permissão de um usuário, qualquer dado que precise ser seguido via variável global, `.bss`/`.data`, ou heap (ponteiros e structs).

Equivalentes em `inicio/`: challenges 5, 7.

### 4.3 `aleatoriedade/` — "esse sorteio é mesmo imprevisível?"

Cobre qualquer desafio cujo resultado deveria parecer aleatório para quem joga, mas na prática depende de um gerador determinístico (PRNG) com semente rastreável ou algoritmo reconhecível (LCG, por exemplo). O aprendizado central é a diferença entre "aleatório" e "determinístico com entropia insuficiente", e quando vale mais a pena prever o algoritmo versus simplesmente automatizar tentativas (brute-force do lado de fora).

Equivalentes em `inicio/`: challenge 6.

### 4.4 `arquivos-e-protocolos/` — "o que está sendo validado fora do processo em si?"

Cobre qualquer desafio em que o dado relevante não vive só na memória do processo, mas **atravessa uma fronteira**: um arquivo em disco com formato próprio (layout de struct serializada, checksum, assinatura), ou uma mensagem trocada entre dois processos (pipes nomeados, sockets). O fio condutor é que, nesses casos, **patch local no binário não resolve o problema de verdade** — é preciso entender o formato ou o protocolo, não só o fluxo de um único executável.

Equivalentes em `inicio/`: challenges 8, 10.

> Nota de nomenclatura: esta trilha já foi cogitada como "programas assinados". Esse nome foi descartado porque gera ambiguidade com assinatura digital real (certificados, Authenticode) — o que não é o que os desafios 8/10 fazem. "Arquivos e protocolos" descreve com precisão o que de fato está em jogo: dados estruturados fora do processo.

### 4.5 `integridade-binario/` — "o programa percebe que está sendo mexido?" (trilha futura, ainda vazia)

É a única trilha sem nenhum precedente em `inicio/`. Cobre anti-debug (`IsDebuggerPresent`, detecção de timing), checksum do próprio código em tempo de execução, ofuscação de fluxo de controle (flattening, opaque predicates) e packers simples. É deliberadamente a trilha mais avançada, porque é a primeira vez que o **próprio binário** se torna um adversário ativo contra a análise, em vez de só validar um dado passivamente.

Quando um LLM for criar o primeiro desafio dessa trilha, o cuidado principal é: ainda assim compilar com `-O0` e documentar explicitamente qual mecanismo de defesa está sendo introduzido, para não misturar "o programa decompila mal porque está otimizado" com "o programa decompila mal porque tem anti-análise de propósito" — são aprendizados diferentes.

---

## 5. Regra de progressão de dificuldade entre trilhas

**O desafio #1 de qualquer trilha nova deve ser mais difícil que o challenge 10 de `inicio/`.** As trilhas novas não reiniciam a régua de dificuldade — elas continuam dali para cima, cada uma aprofundando seu mecanismo específico.

Isso tem uma consequência prática para quem for gerar desafios: antes de escrever o desafio #1 de uma trilha nova, releia o `analise.md` do challenge 7 e do challenge 10 de `inicio/` (os dois mais avançados da trilha introdutória) e garanta que o novo desafio exige pelo menos um passo a mais de raciocínio ou uma camada a mais de indireção do que eles — por exemplo, se `estado-e-sessao/` challenge 1 for sobre permissões, ele deveria envolver algo que o challenge 7 de `inicio/` não tinha (múltiplos usuários na mesma struct, uma lista encadeada em vez de um único ponteiro, uma validação cruzada entre dois campos).

---

## 6. O contrato do `analise.md`

Todo desafio, em qualquer trilha, tem um `analise.md` seguindo **exatamente** esta estrutura (fixada a partir do padrão do `challenge1/analise.md`, o primeiro escrito):

1. **Aviso de spoiler** no topo.
2. **Tabela de resumo**: nível, linguagem, plataforma, objetivo, ferramentas sugeridas.
3. **"O que o código faz"**: narrativa do fluxo, com o trecho de código central citado.
4. **"Pontos fortes"**, separados em duplo olhar — didático (o que o desafio ensina de propósito) e de código (boas práticas defensivas presentes, mesmo que o desafio ainda seja "quebrável").
5. **"Pontos fracos"**: as fraquezas deliberadas que tornam o desafio resolvível, listadas objetivamente.
6. **"Solução passo a passo"**: sempre com um **método recomendado** e, quando fizer sentido, um **caminho alternativo** (ex: patch de fluxo vs. recriar o segredo; força bruta vs. previsão de algoritmo). Isso importa porque o repositório valoriza explicitamente entender o mecanismo, não só "fazer funcionar" — então toda vez que o atalho mais rápido (patch de instrução/NOP) desviaria do aprendizado específico daquele desafio, isso é dito às claras no texto.
7. **"O que este desafio ensina"**: generalização — o princípio de engenharia reversa ou de segurança que fica, além daquele desafio específico.
8. **"Como o desafio poderia ser mais difícil"**: lista de evoluções possíveis — esta seção é o link direto com a seção 5 deste documento (progressão de dificuldade), e é o primeiro lugar que um LLM deve consultar ao imaginar o *próximo* desafio da mesma trilha.

Quando um desafio ainda não foi resolvido/testado na prática (documentado só a partir da leitura do `.c`), isso é declarado explicitamente logo no topo do arquivo, junto ao aviso de spoiler — nunca se apresenta uma solução não verificada como testada.

---

## 7. Convenções técnicas fixas

- **Compilação:** sempre `gcc -O0 <arquivo>.c -o <arquivo>.exe`, sem flags de otimização ou de remoção de símbolos, para a trilha `inicio/` e para qualquer trilha que não seja `integridade-binario/`.
- **Plataforma:** Windows / MinGW-w64, por padrão. Isso explica particularidades recorrentes nos desafios (`__mingw_printf`, convenção de registradores x64 do Windows — RCX/RDX/R8/R9 —, `SetConsoleOutputCP` para acentos).
- **Nome de diretório de desafio:** `challengeN/` dentro de cada trilha, onde N reinicia a contagem em `1` a cada trilha nova (ex: `credenciais/challenge1/`, não um número global contínuo desde o `inicio/`).
- **Arquivos dentro de cada diretório de desafio:** `<nome_descritivo>.c`, `<nome_descritivo>.exe`, `analise.md`. O nome do `.c`/`.exe` descreve o programa (ex: `senha_xor.c`), nunca o número do desafio.
- **Regra de processos múltiplos (herdada do challenge 10):** quando um desafio envolver mais de um executável simulando client-server, o(s) processo(s) que fazem o papel de "servidor fora de alcance" ficam em uma subpasta com nome de aviso explícito (o padrão usado foi `NAOACESSE/`), e o `analise.md` declara no topo a regra de que esse código-fonte não deve ser lido nem o executável depurado — a resolução correta deve passar só pelo canal de comunicação legítimo (pipe, socket).

---

## 8. Checklist para criar um novo desafio (para um LLM seguir)

1. Confirmar a qual trilha o desafio pertence (seção 4) — se nenhuma categoria existente encaixa, isso é sinal de que talvez seja necessária uma trilha nova, não de que o desafio deve ser forçado numa categoria errada.
2. Verificar a regra de progressão (seção 5): o desafio precisa ser mais difícil que o challenge 10 de `inicio/` (se for o #1 de uma trilha nova) ou mais difícil que o desafio anterior da mesma trilha.
3. Escrever o `.c` compilável com `gcc -O0` (exceto `integridade-binario/`, que tem regras próprias a definir quando chegar a hora).
4. Garantir que o desafio ensina **algo que o anterior não ensinou** — não repetir a mesma técnica de ataque sem adicionar uma camada nova de dificuldade ou um mecanismo novo.
5. Escrever o `analise.md` seguindo o contrato da seção 6, sempre indicando se a solução foi testada na prática ou só derivada da leitura do código-fonte.
6. Atualizar o `DESAFIOS.md` com a entrada do novo desafio na trilha correspondente.
7. Se o desafio introduzir um mecanismo genuinamente novo (não previsto nas seções 4.1 a 4.5), parar e propor ao autor se isso merece uma trilha nova antes de simplesmente encaixá-lo em uma existente.

---

## 9. O que este documento não é

Não é um lugar para colar análises de desafios específicos (isso vai nos `analise.md` de cada um) nem para listar o que falta resolver (isso é acompanhamento de progresso, não arquitetura). Se o projeto crescer a ponto de precisar de um board de progresso, isso deve viver em outro arquivo, para que este documento continue sendo só sobre **estrutura e critério de decisão** — o conteúdo que menos muda e mais precisa ser preservado entre conversas, sessões e, possivelmente, diferentes LLMs ajudando ao longo do tempo.