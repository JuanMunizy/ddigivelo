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
| Parser do INI | coberto por teste de regressão (`tests/test_parse_bytes.c`) |
| Pacote `dropin/` | montado com o plugin dentro |
| Detecção automática de batalha | **a derivar** na sua máquina com `tools/find_battle_state.lua` |
| Teste em jogo | não feito aqui — o jogo ainda está sendo instalado |

## Validação executada (29/11/2026)

Com o MinGW e o Python portáteis incluídos em `third_party/`:

```
powershell -ExecutionPolicy Bypass -File tools\build_plugin.ps1
python third_party\python312\python.exe build\abi_test.py
gcc -std=c99 -Wall -DTEST_DLL -shared -o build\test_parse_bytes.dll tests\test_parse_bytes.c -lkernel32 -luser32
python -c "import ctypes; ctypes.WinDLL(r'build\test_parse_bytes.dll').run_tests()"
```

Resultados:

- `build_plugin.ps1`: DLL gerada sem erros.
- `abi_test.py`: `PluginInfo` válida (`Battle2x`, tamanho 8, capacity 15) e
  chamadas `setSpeedup` observadas em `2.0 → 1.0` (o `1.0` final vem do
  `on_disable`).
- `test_parse_bytes`: `OK` — cobre 1 byte, múltiplos bytes, separadores
  `, ; espaço`, ímpar rejeitado, limite `max` e `parse_hex`.

### Bugs corrigidos nesta rodada

- `parse_bytes()` não terminava o buffer `compact` com `\0`: `parse_hex()`
  lia lixo da stack e a assinatura automática podia falhar.
- `parse_hex()` consumia a string inteira em vez de um par de dígitos; agora
  `parse_byte_pair()` lê exatamente dois nibbles.
- `parse_bytes()` retornava `i/2 + 1` (um byte a mais do que o real), o que
  fazia o modo `auto` comparar um byte inexistente.
- `parse_bytes()` com `max` atingido não avançava `i` antes do `break` e
  retornava 0.
- `parse_hex()` fazia `trim()` sobre o buffer do chamador (possível escrita em
  string literal); agora copia para buffer local.
- `on_enable()` podia iniciar mais de um worker se chamado duas vezes; agora
  há guarda com `InterlockedCompareExchange`.
- `on_disable()` podia ter o speedup reaplicado pelo worker antes de ele sair;
  agora espera o evento `worker_done` (até 1 s) antes de forçar `1.0`.
- Log dizia sempre `speedup=2.0` mesmo com `factor` diferente.
- `is_readable()` podia estourar o ponteiro ao somar `query + length`.
- Comentário do INI dizia `F2`; o hotkey correto é `F5`.

> Não houve teste dentro do jogo. O modo `auto` depende de RVA derivado na
> máquina do usuário; os testes acima cobrem apenas ABI, build e parser.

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
├─ tests/
│  └─ test_parse_bytes.c       # regressão do parser do INI (compila o .c real)
├─ build/                      # DLL compilado + harness de teste
├─ dropin/                     # pronto para copiar na raiz do jogo
└─ resources/patches/LEIA.txt  # formato de patches binários
```
