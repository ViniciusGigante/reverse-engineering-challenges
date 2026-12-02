# Glossário de mecanismos de proteção

> Este arquivo existe pra evitar que cada `info.md` de trilha precise reexplicar o mesmo conceito. Quando um `info.md` menciona um mecanismo, ele linka pra entrada correspondente aqui, em vez de reescrever a explicação.
>
> Cada entrada traz: a explicação em linguagem simples primeiro, o termo técnico real (usado pela indústria) entre parênteses, e um exemplo prático de onde ele aparece — seja em software real, seja em algum desafio deste repositório.

---

### Comparação direta de segredo

O programa guarda um valor (senha, serial) e compara com o que você digitou. É o mecanismo mais simples de proteção que existe.

*Exemplo real:* a maioria dos primeiros crackmes de iniciante, e muito software amador antigo.
*Exemplo no repositório:* `inicio/challenge1`.

---

### Licenciamento e ativação online

O programa confere, numa hora ou outra, se existe uma licença válida — seja um arquivo local com assinatura/checksum, seja uma consulta a um servidor. *(termo da indústria: **online license verification / activation**)*

*Exemplo real:* a maioria dos softwares comerciais pagos (ativação por chave de produto, licença em nuvem).
*Exemplo no repositório:* `inicio/challenge8`.

---

### Servidor autoritativo (validação server-side)

Em vez de só checar uma licença, o programa **não deixa a lógica crítica existir no lado do cliente** — a função que importa de verdade roda só no servidor, e o cliente apenas pede e recebe o resultado. O princípio por trás é "nunca confiar no cliente". *(termo da indústria: **authoritative server**)*

*Exemplo real:* a Adobe tem funções nativas (de edição, geração) que rodam do lado do servidor, não no aplicativo instalado — por isso crackear só o app local não libera o recurso. Jogos online também usam isso para a física e as regras do jogo (posição dos jogadores, dano causado).
*Exemplo no repositório:* `inicio/challenge10` (parcialmente — a decisão de acesso é do miniservidor, não do cliente).

---

### Detecção comportamental/estatística

Em vez de comparar um valor contra uma regra fixa ("é zero ou não é zero"), o sistema analisa um **padrão ao longo do tempo** e sinaliza quando algo foge do que é estatisticamente plausível. Não existe "o valor errado" único — existe uma faixa de comportamento esperado, e sair dela é o que entrega quem trapaceou. *(termos da indústria: **statistical outlier analysis**, **anomaly detection**, **trust score**)*

*Exemplo real:* o jogo Grand Chase registra o dano causado por um personagem; se alguém causa uma quantidade de dano incompatível com o tempo decorrido (ex: 10 mil de dano em 5 minutos, fisicamente impossível dentro das regras do jogo), o sistema sinaliza e bane a conta automaticamente, sem precisar de uma assinatura fixa de "cheat conhecido".
*Exemplo no repositório:* ainda não existe nenhum desafio desse tipo — é a mecânica central planejada para a trilha `games/` (conceito do "Merge Plane": validar se a quantidade de moedas e o nível de um avião são plausíveis dado o histórico de eventos e o tempo decorrido).

---

### Ofuscação e anti-tamper (lado do cliente)

O programa dificulta sua própria análise: código ofuscado, checksum do próprio binário em tempo de execução, detecção de debugger (anti-debug), monitoramento de processos suspeitos. Diferente dos mecanismos anteriores, aqui o **próprio binário é o adversário ativo** contra quem está analisando, não só um validador passivo de dado.

*Exemplo real:* sistemas anti-cheat modernos (ex: Vanguard, da Riot Games) rodam monitoramento em nível de kernel desde a inicialização do sistema operacional.
*Exemplo no repositório:* nenhum ainda — é a trilha `integridade-binario/`, planejada e ainda vazia.

---

### Watermarking e fingerprinting

Marcas ocultas (visuais, em arquivo, ou de comportamento de navegador/dispositivo) usadas para **rastrear a origem** de uma cópia não autorizada, ou para diferenciar um humano real de um robô/script automatizado.

*Exemplo real:* sites que pedem um pequeno teste em JavaScript no navegador antes de liberar acesso — isso não é um CAPTCHA necessariamente visível, é uma forma de *fingerprinting* checando características do navegador que um script automatizado normalmente não replica.
*Exemplo no repositório:* nenhum ainda.

---

### Formato de arquivo e protocolo validado

O dado relevante não vive só na memória do processo — ele atravessa uma fronteira: um arquivo em disco com layout e checksum próprios, ou uma mensagem trocada entre dois processos (pipe nomeado, socket). Patch local no binário geralmente não resolve esse tipo de proteção, porque o que decide não está (só) ali.

*Exemplo no repositório:* `inicio/challenge8` (arquivo de licença) e `inicio/challenge10` (protocolo entre dois processos).

---

### Geração/validação por fórmula (keygen)

O "segredo" não é um valor fixo guardado em algum lugar — é uma fórmula que relaciona a entrada (nome, nome de usuário) com a saída esperada (serial, código). Reverter o algoritmo (não um valor) é o que resolve.

*Exemplo no repositório:* `inicio/challenge3`, `inicio/challenge9`.

---

### Estado em memória (sessão)

O programa guarda, durante a execução, algo que muda com o tempo — contador de tentativas, flag de bloqueio, nível de permissão de um usuário — e a decisão de acesso depende desse estado, não só da entrada atual.

*Exemplo no repositório:* `inicio/challenge5`, `inicio/challenge7`.

---

### Aleatoriedade previsível (PRNG fraco)

Um resultado que deveria parecer imprevisível (sorteio, jackpot) na verdade depende de um gerador determinístico com semente rastreável (ex: baseada no horário do sistema) ou um algoritmo público e reconhecível (LCG).

*Exemplo no repositório:* `inicio/challenge6`.