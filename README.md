# ChaOS

**Um sistema operacional independente para x86 de 64 bits, escrito do zero.**

- **Nome:** ChaOS
- **Codinome:** Mailos
- **Versão:** v0.1 - Compilação 0.4.2026
- **Arquitetura-alvo:** x86_64 (modo longo), inicialização por BIOS + VBE
- **Idioma da interface:** português brasileiro

O ChaOS não usa Linux, Windows, macOS, BSD, Android, nenhum kernel pronto,
nenhum ambiente gráfico existente e nenhum componente visual de terceiros.
Carregador de inicialização, núcleo, memória, processos, sistema de arquivos,
drivers, biblioteca gráfica, gerenciador de janelas, tema, fonte e aplicativos
são implementações originais deste projeto.

Arquitetura em **3 pilares**: **bootloader** (`boot/`) → **núcleo** (`kernel/`) → **espaço do usuário** (`usuario/`, interface/apps), com a fronteira feita por chamadas de sistema (`int 0x80`).


## Começando

### Pré-requisitos

`gcc`, `ld`, `nasm`, `make`, `qemu-system-x86_64`, `xorriso` e `python3`.

- Com sudo: `sudo apt-get install build-essential nasm qemu-system-x86 xorriso python3`
- Sem sudo: `scripts/instalar_dependencias.sh` baixa os pacotes e extrai em
  `.ferramentas/prefixo` (os scripts usam essa pasta automaticamente).
- Para conferir: `scripts/verificar_dependencias.sh`

### Compilar e executar pelo VS Code

1. Abra a pasta do projeto no VS Code.
2. Pressione **Ctrl + Shift + B** (tarefa padrão
   *"ChaOS: Compilar, gerar ISO e executar no QEMU"*).

A ISO é gerada na raiz do projeto (`ChaOS-Mailos-v0.1.iso`) e o QEMU abre o sistema em uma
janela. Também há tarefas separadas em `.vscode/tasks.json` para compilar,
reconstruir do zero, executar, depurar (QEMU + GDB), limpar e verificar
dependências.

### Pela linha de comando

```bash
scripts/compilar.sh     # compila e gera a ISO
scripts/executar.sh     # abre o sistema no QEMU
scripts/tudo.sh         # compila e executa
scripts/reconstruir.sh  # limpa e compila tudo do zero
scripts/depurar.sh      # QEMU parado esperando o GDB na porta 1234
scripts/limpar.sh       # remove arquivos gerados
```

## O que já funciona nesta primeira versão

- Carregador de inicialização próprio em dois estágios (assembly), com
  varredura e carga do núcleo, mapa de memória (E820) e configuração VBE.
- Entrada no modo longo de 64 bits com tabelas de páginas próprias.
- GDT, IDT, tratamento de exceções e IRQs (PIC remapeado, PIT a 100 Hz).
- Gerenciador de páginas físicas por bitmap, alocador de memória do núcleo e
  paginação de 4 níveis com páginas de 2 MiB.
- Gerenciamento de processos com PCB, escalonador cooperativo, troca de
  contexto em assembly e uma tarefa de segundo plano real.
- Sistema de arquivos próprio **MAFS**, montado em um disco de 1 MiB em
  memória, com VFS de caminhos, inodes, bitmaps, diretórios e blocos indiretos.
- Drivers de teclado e mouse PS/2 e relógio RTC.
- Interface gráfica própria com área de trabalho, papel de parede, ícones,
  barra de tarefas, notificações, cursor próprio, janelas
  arrastáveis/minimizáveis/maximizáveis e tema Floresta.
- Aplicativos: Arquivos, Configurações, Notas e Monitor do Sistema. Calendário abre pela data na barra de tarefas.
- Interface, mensagens e documentação em português brasileiro.

## Estrutura do projeto

```
ChaOS/
├── boot/                    carregador de inicialização (estágio 1 e 2)
├── kernel/
│   ├── arquitetura/         GDT, IDT, PIC, PIT, stubs de interrupção
│   ├── drivers/             vídeo, teclado, mouse, RTC, som, serial
│   ├── memoria/             páginas físicas, monte (heap), paginação
│   ├── processos/           PCB, escalonador, troca de contexto, tarefas
│   ├── sistema_arquivos/    MAFS e VFS
│   ├── ui/                  biblioteca gráfica, fonte, temas, janelas,
│   │   └── apps/            aplicativos
│   ├── lib/                 texto, memória e formatação própria
│   └── nucleo.c             inicialização do sistema
├── bibliotecas/             bibliotecas do sistema (.bib) incluídas na ISO
├── configuracao/            identidade visual (JSON editável)
├── ferramentas/             geradores e teste automatizado da interface
├── scripts/                 compilação, execução, depuração e limpeza
├── docs/                    arquitetura, identidade, desenvolvimento,
│                            limitações e roteiro
├── .vscode/tasks.json       tarefas do VS Code (Ctrl+Shift+B)
└── Makefile                 compilação do núcleo e das imagens
```

## Documentação

- [Arquitetura](docs/ARQUITETURA.md) - como o sistema é organizado por dentro
- [Identidade visual](docs/IDENTIDADE.md) - filosofia de design e temas
- [Desenvolvimento](docs/DESENVOLVIMENTO.md) - compilar, depurar, testar
- [Limitações](docs/LIMITACOES.md) - o que ainda não existe nesta versão
- [Roteiro](docs/ROADMAP.md) - os próximos passos planejados
