# Pesquisa — arquivos e modding do DSCS Complete Edition (Steam)

Fatos verificados em fontes públicas. Nada aqui é suposição de formato; o que não foi confirmado está marcado.

## Como o jogo expõe assets

O jogo usa o engine interno da Media.Vision ("MVGL"). Os arquivos de dados ficam em `resources/` dentro da pasta de instalação e são arquivos **MDB1** com extensão `.steam.mvgl`.

Arquivos citados por ferramentas e guias públicos:

| Arquivo | Uso observado |
|---|---|
| `DSDB.steam.mvgl` | banco principal de dados do jogo |
| `DSDBS.steam.mvgl` | scripts / texto (citado em guias de undub) |
| `DSDBP.steam.mvgl` | dados/visuais (citado em guias de undub) |
| `DSDBA.steam.mvgl` | assets adicionais; renomear afeta Sistermon Noir |
| `DSDBSP.steam.mvgl` | variante de controle/entrada (carregada quando `controllerType == 1`) |

A ordem de carregamento no DSCSModLoader é: arquivos customizados primeiro, depois `DSDBP`, `DSDBSP` (condicional), `DSDBS`, `DSDBA`, `DSDB`. Isso permite **override por arquivo ou por pasta** sem reempacotar os arquivos vanilla.

## Formatos

| Formato | O que é | Suporte |
|---|---|---|
| MDB1 (`.mvgl`) | arquivo-archive com compressão dobox/lz4 | unpack, unpack de arquivo único, repack, compressão normal/none/advanced |
| MBE | tabelas de dados, extraídas como CSV | unpack/repack; requer `structures/dscs/structure.json` com regex → definição de tabela |
| AFS2 | archive de áudio; arquivos internos em HCA | unpack/repack; HCA → WAV via vgmstream/VGAudio |
| `.nut` | scripts Squirrel | descompilador NutCracker (upstream) |

Asset encryption: **Cyber Sleuth é o único jogo suportado pelo MVGLTools que criptografa assets**. As operações `--game=dscs` fazem de/criptação transparente ao lidar com `.mvgl`. Saves de PC também podem ser de/criptografados.

Field types suportados em MBE: `int8`, `int16`, `int32`, `float`, `string`, `string2`, `string3`, `bool`, `empty`, além de variantes `array` (ex.: `int32 array`).

> Aviso prático das docs upstream: não editar CSV com Microsoft Excel — ele não gera CSV RFC 4180. Usar LibreOffice.

## Ferramentas upstream

- **MVGLTools / MVGLToolsCLI** — `https://github.com/SydMontague/MVGLTools` (BSD-3). Faz unpack/pack de MDB1, MBE, AFS2 e de/criptação.
- **DSCSModLoader** — `https://github.com/SydMontague/DSCSModLoader` (GPLv3). DLL injetada via `freetype.dll` customizado.
  - correção de velocidade de movimento ligada a FPS
  - correção de crash com teclado customizado
  - correção de tela preta no Steam Deck/Gamescope
  - co-save (flags/workspace/scan data)
  - funções Squirrel adicionais (`Debug.Log`, `Digimon.*`, `ModLoader.*`)
  - VSync, limite de FPS, **`Speedup`**, patches binários, plugins
- **DSCSPluginTemplate** — `https://github.com/SydMontague/DSCSPluginTemplate` — API mínima do plugin.
- **SimpleDSCSModManager** — `https://github.com/Pherakki/SimpleDSCSModManager` — gerenciador com patch automático de DB/scripts e perfis.
- **NutCracker** — `https://github.com/SydMontague/NutCracker` — descompilador de scripts Squirrel.
- **Blender-Tools-for-DSCS** — `https://github.com/Pherakki/Blender-Tools-for-DSCS` — modelos/texturas.

## O que o loader sabe sobre o processo

Offsets relativos ao base do módulo principal, extraídos do código do loader:

| Símbolo | RVA |
|---|---|
| `SteamAPI_Init` (ponteiro substituído no bootstrap) | `0x8C09D0` |
| `AppContext` | `0xF208A0` |
| `getGameContext` | `0x1A70D0` |
| `getTimeDelta` | `0x5030d0` |
| `useTargetDelta` | `0x51c8c0` |
| `getTargetFPS` | `0x51c8b0` |
| `getResourceDir` | `0x4f8f60` |
| `addArchiveOverride` | `0x4FD150` |
| `baseUpdateOverride` (hook de delta) | `0x52b6d0` |

`AppContext` começa com vftable, `double timer` (0x08), `float timeDelta` (0x10).
`GameContext` contém ponteiros para `flags`, `digimonCS/HM`, `inventory`, `work`, `player`, `quests`, `digiline`, `settings`, `stats`, `battleBox`, `storyMode` e três ponteiros `unk0x98/0xa0/0xa8` não documentados. **Nenhum campo de estado de batalha foi publicado pelo autor.** Por isso a detecção neste projeto é configurável e derivada localmente.

## Patches binários do loader

Arquivos `.txt` em `resources/patches/`, linha por linha:

```
; comentário
0x227AD6=63
0x57DBDA=90 90
```

Limite de offset verificado no código: `< 0x1029000`. Tokens devem ter dois dígitos hex por byte.

## Referências

- `https://github.com/SydMontague/MVGLTools`
- `https://github.com/SydMontague/DSCSModLoader`
- `https://github.com/SydMontague/DSCSPluginTemplate`
- `https://github.com/Pherakki/SimpleDSCSModManager`
- `https://fearlessrevolution.com/viewtopic.php?t=10562` — tabela da comunidade; valores de velocidade de corrida/caminhada: padrão `0.08`, `0.16` = dobro, `0.32` = 4x. **Isso é velocidade de movimento, não velocidade de batalha.**
- `https://www.nexusmods.com/games/digimonstorycybersleuthcompleteedition/mods`
