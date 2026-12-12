# Air Suppressor

Plugin VST3 de código aberto (MIT) para supressão dinâmica de ressonâncias e harshness.
Escrito do zero com JUCE. Não contém código de nenhum produto proprietário.

## Versão 0.2 (v1)

- **Smart Detect:** 8 bandas que comparam o nível rápido de cada uma com a média lenta e cortam só quando há um pico que se destaca.
- **Modo manual:** um corte fixo na frequência Centre.
- **Controles:** Depth, Selectivity, Sensitivity, Attack, Release, Centre, Width, Low Cut, High Cut, Mix, Trim.
- **Mid/Side** e **Delta** (escutar só o que está sendo removido).
- **Presets:** instrumentos (vocal, guitarra, piano, synth, 808, hats) e três presets de master trap.

## Limitações da v1

- A detecção é multibanda com envelopes, não análise FFT espectral.
- Sem sidechain externo e sem oversampling.
- Os presets de trap são pontos de partida. Não controlam loudness em LUFS.

## Compilar

Pelo GitHub Actions (sem instalar nada): veja o `build.yml` na pasta `.github/workflows`.
