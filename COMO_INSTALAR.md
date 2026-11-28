# Instalação drop-in

O pacote `dropin/` já contém o DSCSModLoader v0.1.1, a configuração e o plugin F5 compilado. Não precisa compilar nada.

## Como instalar

1. Abra a pasta `digimon/dropin/`.
2. Copie **todo o conteúdo** para a raiz onde o jogo está instalado:
   - Steam: botão direito no jogo → Propriedades → Arquivos instalados → pasta de instalação.
   - Mescle pastas quando o Windows perguntar. Não apague os arquivos originais do jogo.
3. Inicie o jogo pelo Steam.
4. Pressione **F5** dentro do jogo para alternar entre 1x e 2x. O estado fica registrado em `resources/battle_speed.log`.

Nota: a config do loader fica em `app_digister/config.toml` com `Speedup=1.0`; o plugin controla o multiplicador em runtime. Se preferir 2x permanente sem plugin, troque essa linha para `Speedup=2.0` e remova `resources/plugins/BattleSpeedPlugin.dll`.

## Batalha 2x sozinha (opcional)

1. Com o jogo fora, rode no Cheat Engine o script `tools/find_battle_state.lua`:
   `Capture("menu")` fora de batalha → entrar em batalha → `Capture("battle")` → `Compare()`.
2. Escolha um RVA estável em `dscs_probe/state_candidates.txt` e edite `resources/battle_speed.ini`:

```
mode=auto
state_rva=0x123456
state_expected=01
state_width=1
```

3. Entre no jogo. O plugin aplica 2x só enquanto o byte casar; F5 continua funcionando como override manual.

## Desinstalar

Remova `app_digister`, `config.toml`, `resources/plugins/BattleSpeedPlugin.dll`, `resources/battle_speed.ini`, `resources/battle_speed.log` e o `freetype.dll` que veio do loader. Os arquivos originais do jogo não foram modificados.

Faça backup dos saves antes de instalar qualquer loader. Após atualização do jogo na Steam, revalide o RVA se estiver usando modo automático.
