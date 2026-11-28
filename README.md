# digimon — Battle 2x (DSCS Complete Edition / Steam)

Mod de aceleração para **Digimon Story: Cyber Sleuth Complete Edition** (Steam), entregue como pasta drop-in: você copia o conteúdo de `dropin/` para a raiz do jogo e roda.

## O que o pacote faz

- `Speedup=1.0` no loader e plugin `BattleSpeedPlugin.dll` em `resources/plugins/`.
- **F5 alterna 1x ↔ 2x** a qualquer momento (mapa, diálogo, batalha).
- Modo `auto` (opcional) acelera **só a batalha** usando uma assinatura derivada no seu PC.
- Sem plugin, o mesmo loader aceita `Speedup=2.0` global — basta editar `app_digister/config.toml`.

## Estado atual

| Peça | Situação |
|---|---|
| Release do DSCSModLoader v0.1.1 | baixado em `third_party/DSCSModLoader-release` |
| Plugin F5 | compilado em `build/BattleSpeedPlugin.dll` e ABI testada com harness |
| Pacote `dropin/` | montado com o plugin dentro |
| Detecção automática de batalha | **a derivar** na sua máquina com `tools/find_battle_state.lua` |
| Teste em jogo | não feito aqui — o jogo ainda está sendo instalado |

## Instalar

1. Abra `digimon/dropin/`.
2. Copie **todo o conteúdo** (`app_digister`, `resources`, `config.toml`, `LICENSE`, `README.md`, `THIRD-PARTY-NOTICE`) para a pasta raiz do jogo.
3. Mescle pastas quando o Windows perguntar. Não apague os arquivos originais do jogo.
4. Inicie pelo Steam. **F5** liga/desliga 2x.

Detalhes e desinstalação: `COMO_INSTALAR.md`.

## Linguagens e ferramentas

| Uso | Linguagem / ferramenta |
|---|---|
| Plugin injetado | C11, ABI nativa do DSCSModLoader, compilado com MinGW-w64 portátil |
| Configuração do mod loader | TOML |
| Configuração do plugin | INI simples (parse próprio, sem dependência) |
| Extração de arquivos do jogo | MVGLToolsCLI (C++, upstream) |
| Derivação da assinatura de batalha | Cheat Engine Lua |
| Build/pacote do release | PowerShell e Python 3.12 portátil |

> Nota de ABI: o loader é compilado com MSVC. O plugin evita objetos C++ na fronteira — a vtable e o `PluginInfo` são escritos em bytes no layout MSVC — por isso compila com MinGW sem risco de `std::string` entre CRTs diferentes.

## Comandos

```
powershell -ExecutionPolicy Bypass -File tools\build_plugin.ps1     # recompila o DLL
powershell -ExecutionPolicy Bypass -File tools\build_dropin.ps1     # (re)monta dropin/
```

## Árvore

```
digimon/
├─ README.md
├─ COMO_INSTALAR.md
├─ CMakeLists.txt
├─ .gitignore
├─ config/
│  ├─ config.toml              # referência do loader
│  └─ battle_speed.ini         # F5, fator, modo, assinatura
├─ src/
│  └─ BattleSpeedPlugin.c      # plugin com ABI nativa
├─ docs/
│  ├─ RESEARCH.md              # formatos do jogo + fontes verificadas
│  ├─ BATTLE_SPEED.md          # global vs batalha e como derivar o estado
│  └─ BUILD.md                 # build, instalação, teste
├─ tools/
│  ├─ build_plugin.ps1         # build com MinGW incluído
│  ├─ build_dropin.ps1         # monta a pasta drop-in
│  ├─ find_battle_state.lua    # Cheat Engine
│  ├─ inspect_mvgl.py          # wrapper do MVGLToolsCLI
│  └─ make_release.py          # zip alternativo
├─ third_party/                # loader, MVGLTools, MinGW, Python, CMake
├─ build/                      # DLL compilado + harness de teste
├─ dropin/                     # pronto para copiar na raiz do jogo
└─ resources/patches/LEIA.txt  # formato de patches binários
```
