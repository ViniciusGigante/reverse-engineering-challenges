# Desafios

Este documento apresenta os desafios do repositório e sua progressão de dificuldade, destacando o mecanismo de validação e a abordagem principal para resolvê-los.

## Challenge 1 — Senha em texto puro

Desafio introdutório com uma senha armazenada diretamente no executável. A validação compara a entrada do usuário com esse valor.

**Abordagem:** análise estática para localizar e extrair a senha diretamente dos dados do executável.

## Challenge 2 — Senha ofuscada

Evolução do primeiro desafio. A senha deixa de estar armazenada em texto puro e passa por uma transformação XOR durante a execução, sendo reconstruída antes da validação.

**Abordagem:** análise dos dados e da rotina de transformação para recuperar a senha original.

## Challenge 3 — Validação por regras

O desafio deixa de depender de uma senha armazenada. O acesso é concedido com base em um conjunto de condições aplicadas ao serial informado, como tamanho, composição numérica, soma dos dígitos e relação entre posições.

**Abordagem:** engenharia reversa da lógica de validação para identificar as condições necessárias e construir um serial válido.

## Challenge 4 — Validação por hash

O desafio não armazena o número original, apenas seu hash de referência. A entrada precisa ter o formato esperado e produzir exatamente o mesmo resultado ao passar pela função de hash.

**Abordagem:** patching do executável para modificar o comportamento da validação e contornar a restrição de acesso.

## Challenge 5 — Terminal bloqueado

O desafio introduz estado em memória. Após três tentativas incorretas, o terminal é bloqueado e deixa de comparar a senha, mesmo que ela seja digitada corretamente depois disso. O objetivo é fazer o terminal voltar a aceitar tentativas.

**Abordagem:** análise do contador de tentativas e da flag de bloqueio, seguida de alteração do estado em memória ou patching do fluxo que decide o bloqueio.

## Challenge 6 — Caça-níqueis

Um jogo de cassino em que o jackpot depende de três símbolos iguais. Os símbolos são sorteados por um gerador congruencial linear próprio, semeado com o horário de execução, então a resposta muda a cada execução. O objetivo é conseguir o jackpot.

**Abordagem:** localizar o estado do gerador e reconstruir o algoritmo para prever os próximos giros, ou aplicar patching na condição de vitória.

## Challenge 7 — Painel com níveis de acesso

Um sistema interno com usuário comum e administrador. O usuário é uma estrutura alocada no heap, apontada por uma variável global, e um comando fora da lista de ajuda só funciona para administradores. O objetivo é executar esse comando restrito.

**Abordagem:** seguir o ponteiro global até a estrutura no heap, localizar o campo de nível de acesso e alterá-lo, ou aplicar patching na checagem de permissão ou na inicialização do usuário.

## Challenge 8 — Licença em arquivo

Um conversor com um recurso disponível apenas na edição PRO. A edição é definida por um arquivo de licença com formato binário próprio, que inclui um cabeçalho e um checksum. Sem uma licença válida, o programa abre em modo gratuito. O objetivo é liberar o recurso PRO.

**Abordagem:** engenharia reversa do formato do arquivo e do cálculo do checksum para forjar uma licença válida, ou patching da verificação que decide o modo de execução.

## Challenge 9 — Keygen

Um programa pede um nome e um serial. O serial não é fixo: ele é calculado a partir do nome por uma fórmula própria. O objetivo é escrever um gerador que produza um serial válido para qualquer nome.

**Abordagem:** engenharia reversa da função de geração para reconstruir o algoritmo e reproduzi-lo em um programa próprio.

## Challenge 10 — Validação em miniservidor

Primeiro desafio com dois executáveis. O `login.exe` pede usuário e senha, e manda tudo para o `miniservidor.exe` por um named pipe; quem decide se o acesso é concedido é o miniservidor, não o login. Em caso de sucesso, o miniservidor devolve um selo (ASCII art) que o login exibe; em caso de falha, esse selo nunca é enviado.

**Regra do desafio:** a pasta `NAOACESSE/` simula um servidor fora do alcance do atacante. Não leia `miniservidor.c`, não abra `miniservidor.exe` em um depurador e não o trate como um crackme comum. A única interação válida com o miniservidor é através do `login.exe` ou da comunicação pelo pipe.

**Abordagem:** patching do `login.exe` mostra "Acesso Liberado!" sem a senha correta, mas sem o selo real (ele nunca chega, porque o miniservidor não o envia); a solução completa, respeitando a regra acima, é automatizar tentativas de senha (um PIN de 4 dígitos) pelo canal legítimo, como um ataque de força bruta contra uma API.