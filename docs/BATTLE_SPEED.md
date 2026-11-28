# Como chegar a 2x

## caminho A — global (funciona agora)

`config.toml` na raiz do jogo:

```
[Patches]
Speedup=2.0
```

O loader multiplica `context->timeDelta` em `baseUpdateOverride` (RVA `0x52b6d0`) e escreve o resultado em `base+0xC3AA58` e `base+0xC3AA5C`. Isso afeta o jogo inteiro: batalha, mapa, menus, diálogo, animações. É o caminho mais curto e o mais confiável.

## caminho B — só batalha (o alvo do plugin)

O plugin usa a API pública `DSCSModLoader::setSpeedup(float)`, que altera o mesmo multiplicador em runtime, e alterna entre `1.0` e o fator configurado quando detecta entrada/saída de batalha.

Três modos em `battle_speed.ini`:

| modo | comportamento |
|---|---|
| `manual` | F5 alterna 1.0 ↔ 2.0. Nenhuma derivação necessária. |
| `global` | 2.0 permanente. Equivale ao caminho A, mas controlado pelo plugin. |
| `auto` | 2.0 enquanto a assinatura de estado indicar batalha. |

### Derivando a assinatura (modo auto)

O loader não expõe estado de batalha. Use `tools/find_battle_state.lua` no Cheat Engine:

1. Abra o jogo, entre no mapa (fora de batalha).
2. Carregue o Lua no CE e rode `Capture("menu")`.
3. Entre em uma batalha e rode `Capture("battle")`.
4. Rode `Compare()`. O script grava `state_candidates.txt` com RVAs de bytes que mudaram.
5. Filtre: o bom candidato muda **no início da batalha** e volta ao valor original no fim. Repita a captura com `Capture("battle2")` e `Capture("after")` para confirmar o retorno.
6. Coloque o RVA e o byte esperado no INI:

```
mode=auto
state_rva=0x123456
state_expected=01
state_width=1
```

Se o byte ficar em estrutura alocada, use cadeia de ponteiros (valores relativos ao base do módulo):

```
state_chain=0xF20758,0x18,0x4
```

O plugin valida cada endereço com `VirtualQuery` antes de ler. Se o endereço não for legível, ele mantém 1.0 e registra no log — nunca desliga o jogo por causa de ponteiro inválido.

### Por que não usar o valor 0.08 da comunidade

O valor `0.08 → 0.16` encontrado na tabela pública é velocidade de **movimento do player**, obtido por ponteiro em Cheat Engine. Batalha usa outro caminho de tempo. Trocar esse valor não acelera turnos nem animações de batalha.

### Riscos observáveis

- `Speedup` alto demais degrada áudio (streaming de HCA não acompanha o delta).
- Flags de estado podem ter valor invertido (0 = em batalha). Ajuste `state_expected`.
- Patch do loader é por build do jogo. Após atualização da Steam, rederive RVA.
