# Bibliotecas do sistema (ChaOS)

Bibliotecas próprias do ChaOS, empacotadas na ISO na pasta `bibliotecas/` com a extensão `.bib`.

## Bibliotecas na ISO

| Biblioteca | Fonte | Descrição |
|------------|-------|-----------|
| `texto.bib` | `kernel/lib/texto.c` | Manipulação de texto e memória (strings, cópia, comparação, busca, etc.) |
| `formatar.bib` | `kernel/lib/formatar.c` | Formatação de texto (saída formatada estilo `printf`, sem dependências) |
| `arquitetura.bib` | `kernel/arquitetura/` | Base x86_64: GDT, IDT/ISR, PIC e temporizador (PIT) |
| `drivers.bib` | `kernel/drivers/` | Drivers do sistema (vídeo, teclado, mouse, RTC, serial) |
| `memoria.bib` | `kernel/memoria/` | Gerência de memória (páginas físicas, monte/heap, paginação) |
| `processos.bib` | `kernel/processos/` | Processos, escalonamento e troca de contexto |
| `sistema_arquivos.bib` | `kernel/sistema_arquivos/` | Sistema de arquivos MAFS e VFS |
| `syscall.bib` | `kernel/syscall.c` | Interface de chamadas de sistema (`int 0x80`) |

## Como são usadas

- Durante a compilação, os módulos são compilados e empacotados como arquivos `.bib` (`ar`) em `build/bibliotecas/`.
- O núcleo é ligado a partir do núcleo central (`nucleo` + entrada) e dessas bibliotecas.
- O espaço do usuário também usa bibliotecas compartilhadas (`texto`, `formatar`) compiladas para o contexto do usuário.
- As bibliotecas são copiadas para a ISO em `bibliotecas/`.

## Observação

O carregador de inicialização carrega o núcleo/espaço do usuário pelos binários principais; as `.bib` na ISO são as bibliotecas próprias do sistema, organizadas e distribuídas junto com a imagem.
