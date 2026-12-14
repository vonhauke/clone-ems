# Monza — como retomar o projeto

Atualizado em 2026-12-13, ao fim da etapa 3 (escuta aprovada pelo Pedro). Se a conversa cair, abra o Claude Code em `C:\Users\pedro\clone-ems` e diga: "leia docs/RETOMAR.md e continue".

## 1. Quem é o Pedro e como trabalhar com ele
- Músico, com experiência em produção de áudio. Conhece pouco de DSP e de estatística.
- Explicar em linguagem simples, sempre com o porquê. Feedback honesto: se algo não dá para fazer com fidelidade, dizer.
- Conversar em **português**. Código, nomes de arquivos e comentários podem ser em inglês.
- Desenvolve no Windows. Testa no MacBook Pro M4 Max com Ableton Live. **Não quer instalar compilador**: a compilação é feita no GitHub Actions.
- Repositório privado: https://github.com/vonhauke/clone-ems (branch `main`).

## 2. O projeto
Dois plugins, **Monza VCS3** e **Monza AKS**, que clonam o EMS VCS3 (Mk2, 1973) e o EMS Synthi AKS (com teclado e sequenciador KS). Os dois usam o mesmo motor de som, que modela o circuito. Formatos: VST3 e Standalone. Sistemas: Windows e macOS Apple Silicon. Tecnologia: C++17, JUCE 8.0.4, CMake.

### Decisões fixas
- Motor em biblioteca C++ **sem JUCE** (`engine/`), testável sozinha.
- Sinais internos em **volts reais**, alimentação +12 V / −9 V. Módulos analógicos a 4× a taxa do host, com oversampling nos blocos não lineares.
- Imperfeições como parâmetros, com um controle global de "tolerância de componentes".
- Matriz 16×16 modelada como **rede resistiva** (pinos são resistores). Layout Synthi/Mk2 como padrão (linhas 1–2 = saídas dos canais; colunas A = saída 1, B = medidor, C = saída 2). Layout Mk1 como modo opcional. Mapas em tabelas fáceis de trocar (`engine/src/matrix.cpp`).
- Plugin é **instrumento** (MIDI sempre funciona) e tem entrada sidechain para as entradas externas. O seletor de Sidechain aparece no Live (risco R1 resolvido).
- Joystick ±1,5 V (manual de serviço `13c5a8.pdf` p.7 e Handbook; SOS diz ~±2 V). Trocado de ±2 V em 2026-12-13.
- Portamento do KS **fora da v1**. Vazamento do anel modelado em volts (típico 5 mVpp, máx. 10 mVpp com entrada de 1,5 Vpp). Níveis de onda de fábrica do `EMS SM.pdf`. Trapézio do envelope ±3 V nos dois plugins.
- Ganho do microfone **×213** (do esquema), não ×100.
- Dial 8 dos osciladores 1 e 2 = **2088 Hz** (calibração de fábrica), não 2093 Hz.
- Painel fiel às fotos, em vetor, **sem** nome nem logotipo da EMS e sem os nomes "VCS3" e "Synthi". Não copiar os acréscimos do Synthi AKS nº 4355.
- Manuais, esquemas e fotos **fora do Git**. Nada copiado de emulações comerciais. As gravações do LeSyntheV5 (CC BY-NC) servem só para comparar, nunca dentro do plugin.

## 3. Regras do processo
1. Etapas pequenas e verificáveis, uma de cada vez. Ao fim de cada uma: build verde no GitHub Actions, testes passando, resumo em linguagem simples e "o que ouvir para conferir".
2. Registrar cada valor-alvo de fábrica em `docs/medicoes.md` (valor-alvo, valor medido, diferença).
3. O que ficou fora do esperado vai para `docs/pendencias.md`, com o motivo.
4. **Trocar de modelo:** Opus na pesquisa, no plano e nas etapas de filtro, anel e matriz. Sonnet no resto. No início de cada etapa, dizer em uma linha qual modelo recomenda e por quê (o Pedro troca com `/model`). Se um teste falhar três vezes seguidas sem causa clara, parar e sugerir o Opus.
5. Os esquemas são digitalizações antigas. Se um valor transcrito contradisser o original ou parecer errado para a função do circuito, **parar e perguntar**.
6. Commits terminam com a linha `Co-Authored-By: <modelo usado> <noreply@anthropic.com>`.

## 4. Etapas
| # | Conteúdo | Situação |
|---|---|---|
| 1 | Esqueleto JUCE + CMake + CI Windows e macOS | **Pronta**, confirmada no Live |
| 2 | Matriz, canais de saída, medidor, entradas, joystick | **Pronta**, confirmada por escuta |
| 3 | Osciladores 1–3 e ruído | **Pronta**, confirmada por escuta no Live/Mac em 2026-12-13 (afinação, seno, pulso, uníssono, joystick, vibrato do Osc 3, ruído) |
| 4 | Filtro e modulador em anel (**Opus**) | Próxima. Ler antes os artigos em `docs/fontes/` |
| 5 | Envelope (trapézio) e reverb de mola | |
| 6 | Entradas externas (sidechain), CV, MIDI | |
| 7 | KS: teclado de 30 notas e sequenciador | |
| 8 | Interface: painéis do VCS3, do Synthi AKS e tampa do KS | |
| 9 | Presets, ajuste fino, otimização de CPU | |

## 5. Mapa do repositório
- `CMakeLists.txt`: raiz. Opções `MONZA_BUILD_PLUGIN` e `MONZA_BUILD_TESTS`. `enable_testing()` fica aqui.
- `engine/`: motor sem JUCE.
  - `include/monza/` (cabeçalhos) e `src/`: `matrix`, `vco`, `noise`, `output_channel`, `input_amp`, `meter`, `oversampler`, `engine`, `version`.
  - `measure/`: funções de medição (Vpp, frequência, THD, ruído...) e `factoryTable()`.
  - `tests/`: Catch2 (smoke, matrix, factory, oscillators).
- `tools/medicoes/main.cpp`: gera a tabela de `docs/medicoes.md`.
- `plugin/`: JUCE. `PluginProcessor` (parâmetros e estado), `MatrixEditor` (**editor provisório**: grade de pinos clicável + sliders; o painel final é a etapa 8). Os dois plugins saem dos mesmos fontes (`MONZA_PANEL_VCS3` / `MONZA_PANEL_AKS`).
- `.github/workflows/build.yml`: três jobs (`engine` no ubuntu, `build` no windows-latest e no macos-latest).
- `docs/`: `pesquisa.md`, `plano.md` (aprovado), `medicoes.md`, `pendencias.md`, este arquivo. `docs/fontes/` e `docs/testes/` **não vão para o Git** (exceto `fontes/pesquisa-base.md`).

## 6. Fontes (em `docs/fontes/`, fora do Git)
Se a pasta sumir, o original está em `C:\Users\pedro\OneDrive\Documentos\Claude\Claude_Apps\Clones_Sintetizadores\EMS`.
- `pesquisa-base.md`: resumo da pesquisa e esquemas transcritos (ponto de partida).
- `13c5a8.pdf`: manual de serviço Synthi A/VCS3 + KS + DK com esquemas (filtro na pág. PDF 17, anel na 19; KS nas págs. 35–56).
- `EMS SM.pdf`: procedimento de teste e calibração de fábrica (fonte dos valores-alvo).
- `EMS-VCS3-schema.pdf`, `ems-synthi-aks-circuit-diagrams-and-service-manual.pdf`: esquemas.
- Manuais de uso e Handbook, notas de clones, fotos.
- **Artigos para a etapa 4** (ainda **não lidos**): `A NONLINEAR DIGITAL MODEL OF THE EMS VCS3 VOLTAGE CONTROLLED FILTER 1.pdf` e `... 2.pdf`, `DAFx11_RingMod.pdf`, `TASLP.2021.3084337.pdf`, `Efficient Architecture and Implementation.pdf`, `A Wave Digital Newton-Raphson Method ... .pdf`, `isbn9789526050164.pdf`, `isbn9789526053684.pdf`, `Csound Synthesis Approach for the iVCS3 iOS App.pdf`, `iVCS3 Paper_DEF_01.pdf`, `guia_tecnico_ems_vcs3.pdf`.

## 7. Como o motor funciona (resumo)
- **Taxa:** núcleo a 4× o host (192 kHz com host a 48 kHz). `Oversampler4` com FIR polifásico. Controles atualizados a cada 32 amostras, knobs suavizados em 10 ms.
- **Matriz:** análise nodal 16×16 (eliminação de Gauss). Pinos: branco 2k7 (5 %), vermelho 2k7 (2 %), verde ≈ 9,24 kΩ (suposição). Colunas de 10 kΩ ao terra. Realimentação das linhas 1–2 com atraso de 1 amostra. CV dos osciladores usa a tensão da amostra anterior.
- **Osciladores (`Vco`):** acumulador de fase com `f = f_ref · 2^(1,5·slope·(dial−dialRef) + trim + CV·sens)`. Osc 1/2: dial 6 = 261 Hz, 0,32 V/oitava. Osc 3: dial 8 = 63 Hz, 0,26 V/oitava. PolyBLEP e PolyBLAMP contra aliasing.
- **Ruído:** gaussiano (soma de 12 uniformes), 3 Vpp (±3σ) sobre largura de banda suposta de 100 kHz. Colour é um filtro complementar passa-baixas/passa-altas em 1254 Hz.
- **Canal de saída:** seguidor → acoplamento AC → filtro de tom de um knob → lei de nível calibrada (tabela) → saturação suave ±7 V. Pan por rede passiva de 1 kΩ.
- **Estado do plugin:** knobs no APVTS; matriz salva como texto de 256 caracteres; semente da tolerância como propriedade.

## 8. Estado atual (fim da etapa 3)
- Último CI: verde nos três jobs. **42 de 42** alvos de fábrica passam (`docs/medicoes.md`).
- Foi corrigido um defeito de infraestrutura: o `ctest` rodava sem testes registrados desde a etapa 1 (a etapa ficava verde sem rodar nada). Agora o CI falha se não achar testes (`--no-tests=error`).
- **Falta a escuta da etapa 3.** Roteiro que o Pedro deve seguir no Live:
  - Pino linha 3 (Osc 1) × coluna A e × coluna C, Osc 1 ramp level 10, Output 1/2 level em 5. Frequency 6 = Dó médio (261 Hz); 8 ≈ 2 kHz.
  - Seno versus rampa; Shape em 5 dá seno quase puro.
  - Linha 4 (Osc 2): pulso e triângulo/rampa; Shape muda a largura.
  - Osc 1 e Osc 2 no mesmo dial: uníssono, sem batimento.
  - Stick X (linha 15) × coluna I: joystick muda a afinação do Osc 1.
  - Osc 3 triângulo (linha 6) × coluna I, nível baixo: vibrato lento.
  - Ruído (linha 7) × A e C, mexendo em Noise colour (grave → branco → agudo).
  - Anotar: estalos, aliasing, CPU do Live.

## 9. Suposições abertas (lista completa em `docs/pendencias.md`)
- Nível DC das ondas do Osc 2/3 não documentado (modelado centrado).
- Faixa do Shape do Osc 1 e atribuição do resistor de 3k3 à rampa.
- Intensidade do vazamento Osc 3 → Osc 2 (inventada; desligado por padrão).
- Largura de banda do ruído (100 kHz, suposta).
- Sem curvatura do conversor exponencial, sem deriva térmica, sem histerese real do Schmitt.
- Estágio JFET do nível de saída é calibrado, não deduzido do circuito.
- Valor do pino verde, sentido do filtro de tom (aprovado na escuta) e layout Mk2 da matriz (deduzido, não confirmado por foto).
- Mola do reverb será simulada sem medição do original.
- CPU ainda não medida; falta pluginval no CI.

## 10. Instalar no Mac (o Live usa a pasta do **sistema**)
1. Baixe o artefato `monza-macos-arm64` da última execução em https://github.com/vonhauke/clone-ems/actions e descompacte.
2. No Terminal (a senha não aparece ao digitar):
```bash
cd /Library/Audio/Plug-Ins/VST3
sudo rm -rf "Monza AKS.vst3" "Monza VCS3.vst3"
sudo cp -R ~/Downloads/"<pasta descompactada>"/*.vst3 .
sudo xattr -dr com.apple.quarantine "Monza AKS.vst3" "Monza VCS3.vst3"
sudo codesign --force --deep -s - "Monza AKS.vst3"
sudo codesign --force --deep -s - "Monza VCS3.vst3"
```
3. Feche e reabra o Live. Em Settings → Plug-Ins, clique em Rescan segurando Option.
4. Abra a janela do plugin pela **chave inglesa** na barra de título do aparelho.
5. Os níveis de saída (Output 1/2 level) começam em 0, então é preciso subir para ~5 para ouvir algo.

## 11. Próximos passos
1. Pedro ouve a etapa 3 e responde. Corrigir o que ele apontar.
2. Pedro troca para o Opus (`/model opus`) e pede a etapa 4.
3. Etapa 4: ler os artigos de `docs/fontes/`, conferir de novo o esquema do filtro e do anel em `13c5a8.pdf`, e só então implementar. Alvos: o filtro auto-oscila só com Response acima de 5, ≈ 1,5 Vpp quase senoidal, Frequency 5 = 261 Hz, faixa de ~10 Hz a 12 kHz; o anel com entradas iguais dá o dobro da frequência, e a rejeição fica em ≈ 60 dB.

## 12. Dicas técnicas do ambiente
- O CI leva alguns minutos. Acompanhar com `gh run list` / `gh run view`.
- O runner `macos-14` não funciona neste repositório privado; usar `macos-latest`.
- A assinatura no CI usa `find -print0` porque os nomes têm espaço ("Monza VCS3").
- Os testes de medição ficam em `engine/measure/` e a tabela é regenerada pelo `monza_medicoes`.
