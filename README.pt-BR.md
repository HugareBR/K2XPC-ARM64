# K2XPC para Linux ARM64

[English](README.md) · **Português**

Uma versão nativa para Linux ARM64 do [K2XPC](https://github.com/dodoflump/K2XPC), de dodoflump, que roda o **Killzone 2** a partir da sua própria cópia do jogo.
Sem FEX, sem Proton e sem emulador de PS3.

**Não oficial e em beta: espere bugs.** Relate os problemas desta versão aqui, e não no projeto K2XPC.

> Nada do jogo é incluído, baixado ou descriptografado. Você precisa da sua própria cópia.

## O que é preciso

- Um aparelho ARM64 com Linux e **Snapdragon 8 Gen 1 ou mais novo** (ARMv8.4), com driver Vulkan (Mesa Turnip, em GPUs Adreno) e glibc 2.38 ou mais nova.
- Cerca de 300 MB livres, além dos arquivos do jogo.
- A sua cópia do Killzone 2: europeia (BCES00081), americana (BCUS98116) ou asiática (BCAS20066), nos formatos abaixo.

## Arquivos suportados

Tudo precisa estar **já descriptografado**, com as suas próprias ferramentas.

| O quê | Formato aceito | Obrigatório? |
|---|---|---|
| O jogo | Uma **pasta** que contenha `PS3_GAME`, ou um **`.iso`** descriptografado (a partir da 1.1.0.1) | Sim |
| Atualização 1.29 | Uma pasta com `USRDIR/EBOOT.elf` | Sim |
| Dados da atualização 1.28 | `added_data_ps3.psarc` e `patch_data_ps3` | Sim (a versão asiática usa os dela) |
| Mapas das DLCs | `dlc_1_data_ps3.psarc`, `dlc_2_data_ps3.psarc`, `dlc_3_data_ps3.psarc` | Opcional |

| Não suportado | O que fazer |
|---|---|
| `.iso` criptografado | Descriptografe antes |
| `.pkg` | Extraia antes |
| `.zip`, `.rar`, `.7z` | Descompacte antes |
| `EBOOT.BIN` | Descriptografe e salve como `EBOOT.elf` |
| `.edat` ainda criptografado | Descriptografe para `.psarc` |

Não extraia os arquivos `.psarc`: eles são usados como estão. O `.iso` é lido direto, sem ser extraído, então não ocupa espaço extra. Ele precisa do FUSE (`fusermount3`), presente em quase todo Linux.

Um exemplo da pasta. Os nomes das pastas de fora não importam:

```
UPDATE AND GAME DATA HERE/
├── meu jogo.iso                (ou uma pasta com PS3_GAME dentro)
└── BCUS98116/
    └── USRDIR/
        ├── EBOOT.elf
        ├── added_data_ps3.psarc
        ├── patch_data_ps3
        └── dlc_1_data_ps3.psarc    (opcional)
```

## Instalação

1. Baixe o `K2XPC-aarch64.AppImage` na [página de Releases](../../releases/latest) e permita a execução: `chmod +x K2XPC-aarch64.AppImage`
2. Abra uma vez. Ele cria a pasta `~/K2XPC`, com `UPDATE AND GAME DATA HERE` dentro.
3. Coloque os arquivos do jogo nela e aperte **SCAN AGAIN**, ou use **CHOOSE FOLDER** se eles estiverem em outro lugar (um cartão SD, por exemplo). A tela mostra o que foi encontrado e o que falta.
4. Aperte **BUILD GAME CODE**. É uma vez só e leva uns 7 minutos em um Snapdragon 8 Elite. Deixe o aparelho na tomada e sem suspender.
5. Aperte **PLAY**. **ADD TO STEAM** coloca o jogo na sua biblioteca da Steam, para o Modo Jogo.

Os saves e as configurações ficam em `~/K2XPC/userdata`: faça backup dessa pasta. Com `--play` nas opções de inicialização, o jogo abre sem passar pela tela de configuração.
**CHECK FOR UPDATES**, na tela de configuração, procura versões novas neste repositório.

## Testado em

| Aparelho | Sistema | Resultado |
|---|---|---|
| AYN Odin 3 (Snapdragon 8 Elite, Adreno 830) | Armada | Uma sessão de 10 minutos na campanha, quase sempre estável a 30 fps com o limite em 30 |

Não testado: outros aparelhos, a campanha completa, o Skirmish e os mapas das DLCs. Se ficar pesado, diminua a resolução e o LEVEL OF DETAIL em PC SETTINGS.

## Código

Este repositório é o código do K2XPC 1.1.0 com as mudanças do ARM64 por cima, em commits próprios. O que mudou e como compilar (em inglês): [docs/ARM64.md](docs/ARM64.md).
O README original é o [README-K2XPC.md](README-K2XPC.md).

## Créditos

- [dodoflump](https://github.com/dodoflump/K2XPC): o K2XPC, que é quase tudo o que está aqui
- [sub0x0ne](https://github.com/sub0x0ne/K2XMac): o K2XMac, de onde veio o código ARM de vetores e ponto flutuante
- [SIMDe](https://github.com/simd-everywhere/simde), SDL 3, FFmpeg, FreeType, LLVM e Python; todas as licenças estão dentro do AppImage (`k2xpc/licenses`)

O K2XPC e o K2XMac não têm arquivo de licença: o código pertence aos autores, e este repositório não concede direitos sobre ele. Se você é um deles e quer alguma mudança ou a remoção, abra uma issue.

Killzone é uma marca da Sony Interactive Entertainment. Este projeto não tem ligação com a Sony nem com a Guerrilla Games.
