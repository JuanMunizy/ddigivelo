# Build, pacote e verificação

## Pacote pronto

`dropin/` já foi montado com o plugin compilado. Para copiar para o jogo, veja `../COMO_INSTALAR.md`.

## Recompilar o plugin (sem Visual Studio)

O MinGW-w64 portátil está em `third_party/mingw`:

```
powershell -ExecutionPolicy Bypass -File tools\build_plugin.ps1
```

Saída: `build/BattleSpeedPlugin.dll`. O script usa `gcc -shared -O2 -s -Wall`.

Também é possível compilar com MSVC via CMake:

```
cmake -S . -B build-msvc -A x64
cmake --build build-msvc --config Release
```

O código-fonte é C11 e usa apenas Win32 + CRT. A ABI do `PluginInfo` é escrita no layout do MSVC (`std::string` inline de 32 bytes), então o DLL funciona com o loader upstream compilado em MSVC. Não use a versão C++ antiga; ela passava `std::string` do libstdc++ pela fronteira.

## Remontar o drop-in

```
powershell -ExecutionPolicy Bypass -File tools\build_dropin.ps1
```

O script detecta automaticamente `build/BattleSpeedPlugin.dll`. Com o plugin presente, ele escreve `Speedup=1.0` em `app_digister/config.toml` e copia o INI para `resources/`. Sem plugin, escreve `Speedup=2.0` (modo global).

## Verificação feita neste ambiente

Um harness em Python (`build/abi_test.py`) carregou o DLL, chamou `getPlugin`, leu `getPluginInfo` pela vtable e confirmou:

- `PluginInfo` com 56 bytes e string inline MSVC válida (`Battle2x`, tamanho 8, ponteiro para o próprio buffer).
- F5 simulado chamou `setSpeedup` com `2.0` e depois `1.0`.
- `onDisable` restaurou `1.0`.

O jogo em si não foi testado — ele ainda estava sendo instalado quando este pacote foi gerado.

## Inspecionar arquivos do jogo

```
python tools/inspect_mvgl.py --cli "third_party/MVGLTools/MVGLToolsCLI.exe" --archive "<jogo>/resources/DSDBS.steam.mvgl" --out work/dsdbS
```

Use o Python portátil incluído: `third_party/python312/python.exe`. A pasta `structures/` do MVGLTools precisa estar no diretório de trabalho do CLI.

## Limites conhecidos

- Detecção automática depende de RVA derivado para a sua versão do jogo.
- O loader é alpha upstream; nomes de API podem mudar entre releases.
- F5 é `VK_F5 = 0x74`; troque `toggle_vk` no INI se quiser outra tecla.
