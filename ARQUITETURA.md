# Arquitetura do repositório `desafios-cracking`

> Este documento não é um guia de uso do repositório (isso é papel do `README.MD` e do `DESAFIOS.md`). Ele existe para registrar **as decisões de estrutura e o raciocínio por trás delas**, para que qualquer pessoa — ou qualquer LLM assistindo na criação de novos desafios — consiga manter a mesma lógica sem precisar reconstruí-la do zero a cada conversa.
>
> Se você é um LLM lendo isto pela primeira vez: trate este arquivo como a fonte de verdade sobre *como pensar* a respeito do repositório, antes de criar, renomear ou mover qualquer coisa.

---

## 1. Premissa do projeto

O autor é um aprendiz de engenharia reversa que está construindo seus próprios crackmes para treinar, propositalmente mais simples que os encontrados em bancos públicos (como o Crackmes.one). A motivação declarada é preencher uma lacuna: a maioria dos desafios públicos já assume anti-debugging, anti-patching e lógica avançada, o que afasta quem está começando do zero absoluto.

Três coisas derivam diretamente dessa premissa, e **nenhuma mudança de estrutura deve contradizê-las**:

1. **Progressão é mais importante que dificuldade isolada.** Um desafio só vale a pena existir se ensinar algo que o anterior não ensinou.
2. **Cada desafio precisa ser compreensível depois de resolvido.** Por isso todo `.c` é compilado sem otimização (`-O0`) — o objetivo é que o código decompilado se pareça o máximo possível com o código-fonte original, preservando nomes de fluxo e variáveis locais reconhecíveis. Otimização agressiva (`-O2`, `-s`) é uma técnica válida para desafios *futuros e avançados*, nunca para a trilha introdutória.
3. **Um desafio nunca é uma réplica funcional do software real — é o menor programa que isola e demonstra o ponto de proteção que interessa.** O objetivo não é recriar o Adobe ou o Grand Chase por inteiro; é extrair *só* o mecanismo que você quer ensinar (ex: "função crítica validada do lado do servidor", "quantidade de recurso plausível dado o tempo decorrido") e construir o programa mínimo que demonstra esse ponto. Isso mantém o repositório leve e focado, e evita que um desafio vire um projeto de software completo por acidente.

---

## 2. A decisão central: trilhas por **tipo de programa**, mecanismo documentado via glossário

A primeira versão deste documento organizava as trilhas por **mecanismo de proteção** (ex: `estado-e-sessao/`, `aleatoriedade/`), com o tipo de programa como só um "tema" dentro de cada uma. Essa decisão foi revertida depois de uma objeção prática: nomes de mecanismo são abstratos demais para quem está começando do zero absoluto — ninguém navegando o repositório pela primeira vez sabe, de antemão, o que significa `estado-e-sessao` ou por que isso é interessante. Nomes de **tipo de programa** (`minijogos/`, `apps-licenciados/`, `games/`) são imediatamente convidativos e compreensíveis, mesmo sem vocabulário técnico prévio.

A decisão final, portanto, é: **trilhas físicas (pastas) organizadas por tipo de programa**, com o mecanismo de proteção **documentado em prosa**, não codificado no nome da pasta — isso preserva o benefício original da ideia anterior (saber qual habilidade transferível está em jogo) sem o custo de nomes pouco convidativos.

Dois artefatos cobrem essa documentação de mecanismo (ver seção 4-A):

- **`GLOSSARIO.md`** (raiz do repositório): define cada mecanismo real de proteção uma única vez, em linguagem simples + termo técnico real entre parênteses + exemplo prático. Pesquisado a partir de como a indústria de verdade nomeia essas categorias (licenciamento/ativação, servidor autoritativo, detecção comportamental/estatística, ofuscação/anti-tamper, watermarking/fingerprinting, formato de arquivo/protocolo, keygen, estado em memória, PRNG previsível), não inventado ad-hoc.
- **`info.md`** (um por trilha): lista os desafios daquela trilha, como um `DESAFIOS.md` em miniatura, e aponta — em linguagem simples, linkando pro `GLOSSARIO.md` quando o termo técnico aparecer — qual é o ponto forte de cada desafio.

Essa divisão de trabalho é o que evita duplicar a mesma explicação de conceito em vários lugares: o conceito é definido **uma vez** no glossário; cada `info.md` só referencia.

A ambiguidade de "um programa pode se encaixar em mais de um tipo" não desaparece com essa escolha — ela é esperada e aceita (ex: um desafio pode ser tematicamente um jogo e, ao mesmo tempo, usar licenciamento). A regra prática é: **cada desafio escolhe um tipo de programa dominante como sua pasta física**, e pode ensinar mais de um mecanismo ao mesmo tempo (o `info.md` e o `analise.md` documentam todos os mecanismos relevantes daquele desafio, não só um).

---

## 3. Estrutura de diretórios

```
desafios-cracking/
├── inicio/                 ← trilha introdutória (os 10 desafios originais, intocados)
│   ├── challenge1/ ... challenge10/
├── minijogos/              ← jogos simples de console/terminal, um processo só
│   ├── challenge1/ ...
│   └── info.md
├── apps-licenciados/       ← licenciamento, ativação, função crítica server-side
│   ├── challenge1/ ...
│   └── info.md
├── games/                  ← jogos complexos (ver seção 4.2 — trilha confirmada, construção futura)
│   └── info.md
├── (outras trilhas de tipo de programa, conforme surgirem)
├── README.MD
├── ARQUITETURA.md          ← este arquivo
├── GLOSSARIO.md            ← mecanismos de proteção reais, definidos uma única vez
└── DESAFIOS.md             ← índice narrativo de todos os desafios, por trilha
```

### Por que `inicio/` existe como trilha isolada, em vez de distribuir os 10 desafios nas trilhas novas

Os 10 desafios de `inicio/` **misturam, propositalmente, vários mecanismos diferentes em sequência numérica crescente** (challenge 1 = credencial em texto puro, challenge 5 = estado em memória, challenge 6 = aleatoriedade, challenge 8 = arquivo, challenge 10 = protocolo). Isso é correto *para uma trilha introdutória*, cujo objetivo é dar um gostinho de cada categoria antes da pessoa escolher onde se aprofundar. Mas é incorreto como critério de organização permanente, porque esconde a relação entre desafios do mesmo mecanismo (ex: challenge 5 e challenge 7 são ambos "estado em memória", mas estão a dois números de distância, sem nenhuma indicação disso).

**Regra:** os 10 diretórios de `inicio/` nunca são renomeados, movidos de lugar ou re-sequenciados. Eles são a prova de conceito de que a progressão de dificuldade 1→10 funciona, e servem de referência de calibração de dificuldade para a primeira entrada de cada trilha nova (ver seção 5).

---

## 4. As trilhas definidas e o raciocínio de cada uma

Cada trilha é um **tipo de programa**, não um mecanismo. O(s) mecanismo(s) que cada desafio ensina são documentados no `info.md` da trilha e no `analise.md` do desafio, usando os termos definidos em `GLOSSARIO.md` — nunca codificados no nome da pasta.

### 4.1 `apps-licenciados/` — ferramentas e aplicativos com algum recurso pago/bloqueado

Cobre desafios cujo disfarce é um aplicativo "comercial": um conversor, uma ferramenta, um editor, algo com uma função básica grátis e um recurso extra que só libera mediante licença/ativação. O mecanismo típico é **licenciamento e ativação** (seção correspondente no glossário), podendo evoluir para **servidor autoritativo** em desafios mais avançados (a função paga de verdade não existe no cliente, só no "servidor").

Equivalentes em `inicio/`: challenge 8 (ainda dentro de `inicio/`, não duplicado aqui — ver seção 3 sobre `inicio/` permanecer intocado).

Inspiração real citada pelo autor: Adobe (funções nativas que rodam do lado do servidor, não só uma checagem de licença local).

### 4.2 `minijogos/` — jogos simples, console/terminal, um processo só

Cobre jogos pequenos e leves (Minesweeper e equivalentes), sem gráfico além de texto, sem rede. O mecanismo típico aqui tende a ser **estado em memória** (tabuleiro, pontuação, vidas) e **aleatoriedade previsível** (sorteio de posições, cartas, símbolos).

Equivalentes em `inicio/`: challenge 5, 6, 7 ensinam peças desse mesmo tipo de mecanismo, mas em disfarces diferentes (terminal bloqueado, caça-níquel, painel admin) — permanecem em `inicio/`, não são duplicados aqui.

### 4.3 `games/` — jogos com mecânica de progressão e validação de trilha de eventos (confirmada, construção futura)

Trilha confirmada, mas sem desafio construído ainda no momento em que este documento foi escrito. O mecanismo central planejado é a **detecção comportamental/estatística** (ver glossário): validar se um resultado (moedas ganhas, nível de progresso) é plausível dado o histórico de eventos e o tempo decorrido — diferente de "estado em memória" simples, porque aqui não existe um único valor certo/errado, existe uma faixa de comportamento esperado.

**Restrição importante de escopo (ligada ao princípio 3 da seção 1):** o objetivo não é recriar um jogo completo (o autor citou o Grand Chase, ~14GB, como inspiração de mecânica, mas explicitamente **não** como algo a reconstruir). A ideia de desafio em mente é inspirada no jogo mobile *Merge Plane*: um avião percorre um circuito, cada volta completa gera moedas, moedas acumuladas compram novos aviões de nível 1, e dois aviões do mesmo nível podem ser fundidos em um de nível superior. Tudo isso é simulável em texto puro, com contadores e um array de níveis — sem gráfico, sem engine, sem rede — enquanto ainda preserva o ponto didático central: auditar se a progressão (moedas, nível alcançado) é consistente com o tempo decorrido e o histórico de fusões.

Por ensinar um mecanismo sem nenhum precedente em `inicio/`, o primeiro desafio desta trilha deve, por padrão, mirar o nível mais avançado da régua de dificuldade (ver seção 5) — não é um bom candidato a trilha "fácil".

### 4.4 Trilhas futuras não definidas ainda

Outros tipos de programa vão naturalmente precisar de trilha própria conforme surgirem ideias — por exemplo, algo em torno de **detecção de bot/fingerprinting** (um app que simula um "portão" que só libera acesso a quem passa num teste de comportamento, inspirado nos testes de JavaScript em navegador que sites usam) ou **ofuscação e anti-tamper** (a trilha "integridade-binario" cogitada anteriormente, ainda sem nome de tipo-de-programa definido e sem desafio construído). Novas trilhas são criadas sob demanda, seguindo o checklist da seção 8 — este documento não tenta prever todo o catálogo de antemão.

---

## 5. Regra de progressão de dificuldade entre trilhas

**O desafio #1 de qualquer trilha nova deve ser mais difícil que o challenge 10 de `inicio/`.** As trilhas novas não reiniciam a régua de dificuldade — elas continuam dali para cima, cada uma aprofundando seu mecanismo específico.

Isso tem uma consequência prática para quem for gerar desafios: antes de escrever o desafio #1 de uma trilha nova, releia o `analise.md` do challenge 7 e do challenge 10 de `inicio/` (os dois mais avançados da trilha introdutória) e garanta que o novo desafio exige pelo menos um passo a mais de raciocínio, uma camada a mais de indireção, ou um mecanismo (`GLOSSARIO.md`) sem precedente nenhum em `inicio/`. Um bom exemplo é a trilha `games/` (seção 4.3): seu primeiro desafio não é só "mais um estado em memória com permissões" (o que o challenge 7 de `inicio/` já cobre) — ele introduz **detecção comportamental/estatística**, um mecanismo inteiramente novo, o que justifica mirar o nível mais avançado da régua desde a primeira entrada.

---

## 6. O contrato do `analise.md`

Todo desafio, em qualquer trilha, tem um `analise.md` seguindo **exatamente** esta estrutura (fixada a partir do padrão do `challenge1/analise.md`, o primeiro escrito):

1. **Aviso de spoiler** no topo.
2. **Tabela de resumo**: nível, linguagem, plataforma, objetivo, ferramentas sugeridas, e **mecanismo(s)** (usando os termos definidos em `GLOSSARIO.md`, linkando pra lá — um desafio pode ter mais de um mecanismo).
3. **"O que o código faz"**: narrativa do fluxo, com o trecho de código central citado.
4. **"Pontos fortes"**, separados em duplo olhar — didático (o que o desafio ensina de propósito) e de código (boas práticas defensivas presentes, mesmo que o desafio ainda seja "quebrável").
5. **"Pontos fracos"**: as fraquezas deliberadas que tornam o desafio resolvível, listadas objetivamente.
6. **"Solução passo a passo"**: sempre com um **método recomendado** e, quando fizer sentido, um **caminho alternativo** (ex: patch de fluxo vs. recriar o segredo; força bruta vs. previsão de algoritmo). Isso importa porque o repositório valoriza explicitamente entender o mecanismo, não só "fazer funcionar" — então toda vez que o atalho mais rápido (patch de instrução/NOP) desviaria do aprendizado específico daquele desafio, isso é dito às claras no texto.
7. **"O que este desafio ensina"**: generalização — o princípio de engenharia reversa ou de segurança que fica, além daquele desafio específico.
8. **"Como o desafio poderia ser mais difícil"**: lista de evoluções possíveis — esta seção é o link direto com a seção 5 deste documento (progressão de dificuldade), e é o primeiro lugar que um LLM deve consultar ao imaginar o *próximo* desafio da mesma trilha.

Quando um desafio ainda não foi resolvido/testado na prática (documentado só a partir da leitura do `.c`), isso é declarado explicitamente logo no topo do arquivo, junto ao aviso de spoiler — nunca se apresenta uma solução não verificada como testada.

---

## 6-A. O contrato do `info.md` (um por trilha)

Todo diretório de trilha de tipo-de-programa (exceto `inicio/`, que já tem seu próprio `DESAFIOS.md` cumprindo esse papel) tem um `info.md` na raiz, com esta estrutura:

1. **Que tipo de software é esse, e por que ele costuma se proteger.** Contexto breve — pode citar um exemplo real conhecido (como os exemplos de Adobe/Grand Chase que originaram as trilhas `apps-licenciados/` e `games/`), deixando claro que os desafios da trilha são *inspirados* nesses exemplos, nunca réplicas deles (ver princípio 3, seção 1).
2. **Tabela de desafios da trilha**, no mesmo espírito do `DESAFIOS.md` da raiz, mas escopada só a essa trilha, com uma coluna de **ponto(s) forte(s)**: a explicação do mecanismo em linguagem simples, com o termo técnico entre parênteses linkando pra entrada correspondente em `GLOSSARIO.md`.
3. **O que a pessoa vai precisar aprender ou enfrentar** nessa trilha como um todo — um parágrafo de fechamento, dando o fio condutor entre os desafios (por que estão todos na mesma trilha, o que eles têm em comum além do tema de disfarce).

Um `info.md` de trilha ainda sem nenhum desafio construído (como `games/` no momento em que este documento foi escrito) ainda existe, mas com a tabela vazia e uma nota explícita de que a trilha está confirmada, porém aguardando o primeiro desafio.

---

## 7. Convenções técnicas fixas

- **Compilação:** sempre `gcc -O0 <arquivo>.c -o <arquivo>.exe`, sem flags de otimização ou de remoção de símbolos, para a trilha `inicio/` e para qualquer trilha que não seja `integridade-binario/`.
- **Plataforma:** Windows / MinGW-w64, por padrão. Isso explica particularidades recorrentes nos desafios (`__mingw_printf`, convenção de registradores x64 do Windows — RCX/RDX/R8/R9 —, `SetConsoleOutputCP` para acentos).
- **Nome de diretório de desafio:** `challengeN/` dentro de cada trilha, onde N reinicia a contagem em `1` a cada trilha nova (ex: `credenciais/challenge1/`, não um número global contínuo desde o `inicio/`).
- **Arquivos dentro de cada diretório de desafio:** `<nome_descritivo>.c`, `<nome_descritivo>.exe`, `analise.md`. O nome do `.c`/`.exe` descreve o programa (ex: `senha_xor.c`), nunca o número do desafio.
- **Regra de processos múltiplos (herdada do challenge 10):** quando um desafio envolver mais de um executável simulando client-server, o(s) processo(s) que fazem o papel de "servidor fora de alcance" ficam em uma subpasta com nome de aviso explícito (o padrão usado foi `NAOACESSE/`), e o `analise.md` declara no topo a regra de que esse código-fonte não deve ser lido nem o executável depurado — a resolução correta deve passar só pelo canal de comunicação legítimo (pipe, socket).

---

## 8. Checklist para criar um novo desafio (para um LLM seguir)

1. Confirmar a qual trilha de **tipo de programa** o desafio pertence (seção 4) — se nenhum tipo existente encaixa (e o disfarce não é só uma variação de um já existente), isso é sinal de que talvez seja necessária uma trilha nova, não de que o desafio deve ser forçado numa categoria errada.
2. Verificar o princípio do programa mínimo (seção 1, item 3): o desafio isola o mecanismo que interessa, sem tentar ser uma réplica funcional completa do software real que o inspirou.
3. Confirmar qual(is) mecanismo(s) (seção `GLOSSARIO.md`) o desafio vai ensinar — se for um mecanismo sem entrada ainda no glossário, escrever a entrada nova lá antes de prosseguir.
4. Verificar a regra de progressão (seção 5): o desafio precisa ser mais difícil que o challenge 10 de `inicio/` (se for o #1 de uma trilha nova) ou mais difícil que o desafio anterior da mesma trilha.
5. Escrever o `.c` compilável com `gcc -O0` (exceto trilhas de ofuscação/anti-tamper, que terão regras próprias a definir quando chegarem a existir).
6. Garantir que o desafio ensina **algo que o anterior não ensinou** — não repetir a mesma técnica de ataque sem adicionar uma camada nova de dificuldade ou um mecanismo novo.
7. Escrever o `analise.md` seguindo o contrato da seção 6 (incluindo o campo de mecanismo linkado ao glossário), sempre indicando se a solução foi testada na prática ou só derivada da leitura do código-fonte.
8. Atualizar o `info.md` da trilha (contrato da seção 6-A) e o `DESAFIOS.md` da raiz com a entrada do novo desafio.
9. Se o desafio introduzir um **tipo de programa** genuinamente novo (não previsto na seção 4), parar e propor ao autor se isso merece uma trilha nova antes de simplesmente encaixá-lo em uma existente.

---

## 9. O que este documento não é

Não é um lugar para colar análises de desafios específicos (isso vai nos `analise.md` de cada um) nem para listar o que falta resolver (isso é acompanhamento de progresso, não arquitetura). Se o projeto crescer a ponto de precisar de um board de progresso, isso deve viver em outro arquivo, para que este documento continue sendo só sobre **estrutura e critério de decisão** — o conteúdo que menos muda e mais precisa ser preservado entre conversas, sessões e, possivelmente, diferentes LLMs ajudando ao longo do tempo.