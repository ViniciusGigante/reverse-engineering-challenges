# Desafios de Engenharia Reversa

Repositório pessoal criado por uma aprendiz de engenharia reversa, com o propósito de desenvolver e praticar habilidades de análise de executáveis e cracking.

## Objetivo

Criar desafios próprios, com executáveis deliberadamente mais simples e triviais de resolver do que os encontrados no [Crackmes.one](https://crackmes.one).

A proposta surgiu da dificuldade de iniciantes em lidar com desafios que apresentam mecanismos avançados de anti-debugging, anti-patching e rotinas complexas, que exigem conhecimentos muito além dos fundamentos de engenharia reversa.

Este repositório busca preencher essa lacuna por meio de desafios progressivos, desenvolvidos para permitir o aprendizado gradual de análise de código compilado, Assembly, validação de dados e patching.

## Arquitetura

Cada diretório representa um desafio independente, e o nome do código-fonte descreve o programa:

```text
desafios-cracking/
├── challenge1/
│   ├── senha_texto_puro.c
│   └── analise.md
├── challenge2/
│   ├── senha_xor.c
│   └── analise.md
├── challenge3/
│   ├── serial_regras.c
│   └── analise.md
├── challenge4/
│   └── numero_hash.c
├── challenge5/
│   └── terminal_bloqueado.c
├── challenge6/
│   └── jackpot.c
├── challenge7/
│   └── painel_admin.c
├── challenge8/
│   └── conversor_licenca.c
├── challenge9/
│   └── nome_serial.c
└── challenge10/
    ├── login.c
    └── NAOACESSE/
        └── miniservidor.c
```

- **`<nome>.c`:** código-fonte do executável proposto como desafio.
- **`<nome>.exe`:** executável já compilado, para treinar sem instalar um compilador.
- **`analise.md`:** documentação das investigações e descobertas realizadas durante a engenharia reversa.

Cada desafio possui seu próprio diretório, mantendo os códigos e suas respectivas análises organizados e independentes. A lista completa dos desafios, com o mecanismo de cada um, está em [DESAFIOS.md](DESAFIOS.md).

> **Challenge 10:** a pasta `NAOACESSE/` simula um servidor fora do alcance de quem ataca. Não abra o código-fonte nem o executável dela; a regra é resolver o desafio só através do `login.exe` e da comunicação entre os dois processos.

## Como compilar

Os desafios foram pensados para serem compilados sem otimização, para que variáveis e fluxo de controle apareçam no executável de forma legível:

```bash
gcc -O0 jackpot.c -o jackpot.exe
```