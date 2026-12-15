# Monza — como retomar o projeto

Atualizado em 2026-12-15, com a etapa 4 confirmada por escuta. Este arquivo é o único documento necessário para retomar: ele aponta para os outros. Se a conversa cair, abra o Claude Code em `C:\Users\pedro\clone-ems` e diga: "leia docs/RETOMAR.md e continue".

## 1. Quem é o Pedro e como trabalhar com ele
- Músico, com experiência em produção de áudio. Conhece pouco de DSP e de estatística.
- Explicar em linguagem simples, sempre com o porquê. Feedback honesto: se algo não dá para fazer com fidelidade, dizer.
- Conversar em **português**. Código, nomes de arquivos e comentários podem ser em inglês.
- Desenvolve no Windows. Testa no MacBook Pro M4 Max com Ableton Live. **Não quer instalar compilador**: a compilação é feita no GitHub Actions.
- Repositório privado: https://github.com/vonhauke/clone-ems (branch `main`).
- **Ao pedir um teste, dar a configuração completa**: o valor de cada controle (inclusive os que ficam em 0) e cada pino (linha × coluna, cor). Ele se perde com listas parciais. Dizer também o que deve aparecer no Tuner e no Spectrum do Live, que são as ferramentas de conferência dele.
- Ele põe os prints em `docs/testes/` e move os já vistos para `docs/testes/old/`. **Abrir todas as imagens da pasta**, sem pular nenhuma. No máximo 8 por chamada do REPL.
- Armadilhas de leitura no Live: o Tuner erra notas acima de ~15 kHz e mostra um subharmônico (ex.: 18 kHz aparece como 5996 Hz). O traço "Max" do Spectrum guarda picos antigos.
- Ele baixa os artefatos para `/Users/Pedro/Downloads/monza-macos-arm64`. Nos comandos de Terminal, escrever o caminho real, sem `<...>`, porque ele copia literalmente.
- O build só acontece no CI, então cada passo termina em commit e push. Mudanças de valor que contradizem uma decisão registrada exigem a aprovação dele antes.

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
| 4 | Filtro e modulador em anel (**Opus**) | **Pronta e confirmada por escuta** (57/57 alvos; VCS3 e AKS, 14–15/12) |
| 5 | Envelope (trapézio) e reverb de mola | |
| 6 | Entradas externas (sidechain), CV, MIDI | |
| 7 | KS: teclado de 30 notas e sequenciador | |
| 8 | Interface: painéis do VCS3, do Synthi AKS e tampa do KS | |
| 9 | Presets, ajuste fino, otimização de CPU | |

## 5. Mapa do repositório
- `CMakeLists.txt`: raiz. Opções `MONZA_BUILD_PLUGIN` e `MONZA_BUILD_TESTS`. `enable_testing()` fica aqui.
- `engine/`: motor sem JUCE.
  - `include/monza/` (cabeçalhos) e `src/`: `matrix`, `vco`, `noise`, `filter`, `ring_mod`, `output_channel`, `input_amp`, `meter`, `oversampler`, `engine`, `version`. Chaves de tolerância em `tolerance.h` (`tolkey`).
  - `measure/`: funções de medição (Vpp, frequência, THD, ruído...) e `factoryTable()`.
  - `tests/`: Catch2 (smoke, matrix, factory, oscillators, filter_ring). `test_factory` falha se qualquer linha da `factoryTable()` sair da janela.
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
- **Artigos da etapa 4** (lidos: os dois de Civolani & Fontana, o guia do Zambon, o do iVCS3; o `DAFx11_RingMod.pdf` é de anel de diodos e não se aplica): `A NONLINEAR DIGITAL MODEL OF THE EMS VCS3 VOLTAGE CONTROLLED FILTER 1.pdf` e `... 2.pdf`, `DAFx11_RingMod.pdf`, `TASLP.2021.3084337.pdf`, `Efficient Architecture and Implementation.pdf`, `A Wave Digital Newton-Raphson Method ... .pdf`, `isbn9789526050164.pdf`, `isbn9789526053684.pdf`, `Csound Synthesis Approach for the iVCS3 iOS App.pdf`, `iVCS3 Paper_DEF_01.pdf`, `guia_tecnico_ems_vcs3.pdf`.

## 7. Como o motor funciona (resumo)
- **Taxa:** núcleo a 4× o host (192 kHz com host a 48 kHz). `Oversampler4` com FIR polifásico. Controles atualizados a cada 32 amostras, knobs suavizados em 10 ms.
- **Matriz:** análise nodal 16×16 (eliminação de Gauss). Pinos: branco 2k7 (5 %), vermelho 2k7 (2 %), verde ≈ 9,24 kΩ (suposição). Colunas de 10 kΩ ao terra. Realimentação das linhas 1–2 com atraso de 1 amostra. CV dos osciladores usa a tensão da amostra anterior.
- **Osciladores (`Vco`):** acumulador de fase com `f = f_ref · 2^(1,5·slope·(dial−dialRef) + trim + CV·sens)`. Osc 1/2: dial 6 = 261 Hz, 0,32 V/oitava. Osc 3: dial 8 = 63 Hz, 0,26 V/oitava. PolyBLEP e PolyBLAMP contra aliasing.
- **Ruído:** gaussiano (soma de 12 uniformes), 3 Vpp (±3σ) sobre largura de banda suposta de 100 kHz. Colour é um filtro complementar passa-baixas/passa-altas em 1254 Hz.
- **Canal de saída:** seguidor → acoplamento AC → filtro de tom de um knob → lei de nível calibrada (tabela) → saturação suave ±7 V. Pan por rede passiva de 1 kΩ.
- **Joystick:** ±1,5 V vezes o Range (pot linear). Pelo pino de 2k7 perde ~2 %. Medido no Mac: X ou Y em 0,25 → 577 Hz, 0,5 → 1276 Hz, 1,0 → 6231 Hz, com o Osc 1 em 261 Hz.
- **Filtro (`Filter`):** escada de diodos de Civolani & Fontana (DAFx-08, eq. 30), 4 estados com tanh, regra trapezoidal + Newton-Raphson (3 a 5 iterações). `kf = 0,5 + 4,85·Response/5` (oscila acima de 5). I0 = 33,15 µA·2^(1,1·(F−5) + CV/(0,2 V·0,787)). Saída = 6,446·kf·v4. Entrada ×0,2115 (R84/R85). Slew do CV de 8,9 ms (C31), ligado por padrão. Ruído interno de 1 µV para a oscilação começar sozinha. As constantes vieram de um protótipo em Python que não está no Git; se precisar, refazer a partir de `filter.cpp`.
- **Anel (`RingMod`):** `4·tanh(0,73·a)/0,73 · tanh(0,35·b)/0,35`, mais vazamento de fundamental e 2º harmônico, limite de 3 V de pico, passa-altas de 9,4 Hz nas entradas e de 2 Hz na saída.
- **Ligações no motor:** filtro e anel leem as colunas da amostra anterior (H, N; E, F) e viram "ondas" `WFilter` e `WRing` com pots de nível log de 5K, como os osciladores.
- **Matriz, layout Synthi/Mk2 (padrão).** Linhas: 1 Out 1, 2 Out 2, 3 Osc 1, 4 Osc 2, 5 Osc 3 quadrada, 6 Osc 3 triângulo, 7 Ruído, 8 In 1, 9 In 2, 10 Filtro, 11 Trapézio, 12 Sinal do envelope, 13 Anel, 14 Reverb, 15 Stick X, 16 Stick Y. Colunas: A Out 1, B Medidor, C Out 2, D Entrada do envelope, E Anel A, F Anel B, G Entrada do reverb, H Entrada do filtro, I Osc 1 f, J Osc 2 f, K Osc 3 f, L Decay, M Mix do reverb, N Filtro f, O Nível Out 1, P Nível Out 2. Envelope e reverb ainda são fontes mudas.
- **Estado do plugin:** knobs no APVTS; matriz salva como texto de 256 caracteres; semente da tolerância como propriedade.

## 8. Estado atual (etapa 4 confirmada por escuta)
- Último CI (commit `dc020f4`): verde nos três jobs. **57 de 57** alvos de fábrica passam (`docs/medicoes.md`), 17 deles do filtro e do anel.
- Filtro: modelo de Civolani & Fontana, calibrado pelos alvos de fábrica. Anel: célula de Gilbert com vazamento em volts. Decisões e suposições em `docs/pendencias.md`, seção "Etapa 4".
- Parâmetros novos: Filter frequency, Filter response, Filter level, Filter CV slew (original), Ring modulator level.
- **Escuta da etapa 4 feita (14–15/12, VCS3 e AKS): tudo bateu.** Filtro oscilando em 261 Hz, varredura, limiar perto de 5, filtragem e slew conforme o roteiro. Anel: Tuner 522,0 Hz com senoide × triângulo; sem a entrada B o pico cai de ~-15 dB para ~-72 dB (~57 dB de rejeição, o manual pede ≥ 50). **Armadilha do teste do anel:** zerar Osc 1 ramp level. Com a rampa ligada o produto tem componente em 261 Hz e o Tuner lê 261 (não é defeito). Cada plugin guarda seus próprios controles. Roteiro usado (base: tudo em 0 e sem pinos, menos Output 1 level e Output 2 level em 5): tudo em 0 e sem pinos, menos Output 1 level e Output 2 level em 5.
  1. **Filtro oscilando:** linha 10 (Filter) × colunas A e C. Filter response 10, Filter level 10, Filter frequency 5. Tuner: Dó, 261 Hz; Spectrum: um pico, quase seno. Girar Frequency de 0 a 10: de ~7 Hz até ~11,6 kHz.
  2. **Limiar:** baixar Filter response de 10 até a oscilação sumir. Deve sumir perto de 5.
  3. **Filtrando:** Osc 1 ramp level 10, Osc 1 frequency 5. Linha 3 (Osc 1) × coluna H (Filt in), linha 10 × A e C, Filter level 10, Response 0. Girar Filter frequency: o brilho fecha. Response entre 4 e 5: pico ressonante.
  4. **Slew:** linha 6 (Osc 3 tri) × coluna N (Filt f), Osc 3 tri level 3, Osc 3 frequency 8. Comparar Filter CV slew ligado e desligado.
  5. **Anel:** Osc 1 sine level 10, **Osc 1 ramp level 0**, e Osc 2 tri/ramp level 10, as duas frequências em 6. Linha 3 × coluna E (Ring A), linha 4 × coluna F (Ring B), linha 13 (Ring) × A e C, Ring modulator level 10. Tuner: Dó uma oitava acima (522 Hz). Mexer em Osc 2 frequency: sons metálicos. Tirar o pino da coluna F: quase silêncio.
  6. Anotar: estalos, aliasing, CPU do Live.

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
sudo cp -R /Users/Pedro/Downloads/monza-macos-arm64/*.vst3 .
sudo xattr -dr com.apple.quarantine "Monza AKS.vst3" "Monza VCS3.vst3"
sudo codesign --force --deep -s - "Monza AKS.vst3"
sudo codesign --force --deep -s - "Monza VCS3.vst3"
```
3. Feche e reabra o Live. Em Settings → Plug-Ins, clique em Rescan segurando Option.
4. Abra a janela do plugin pela **chave inglesa** na barra de título do aparelho.
5. Os níveis de saída (Output 1/2 level) começam em 0, então é preciso subir para ~5 para ouvir algo.

## 11. Próximos passos
1. ~~Escuta da etapa 4~~ (feita, 15/12).
2. Medir aliasing e CPU do filtro (roda a 4×; o plano admitia 8×).
3. Etapa 5 (envelope e reverb de mola). Modelo: pela regra 4, Sonnet basta. Seguir `docs/plano.md` (envelope com Q48 como resistor controlado e re-disparo a partir da tensão atual; mola com allpass dispersivo e atraso de 59 ms, como o iVCS3).
4. Pendências que podem voltar à pauta: filtro pós-1974 (5º polo, 24 dB), deriva térmica, pluginval no CI, CPU.


## 12. Dicas técnicas do ambiente
- O CI leva alguns minutos. Acompanhar com `gh run list` / `gh run view`.
- O runner `macos-14` não funciona neste repositório privado; usar `macos-latest`.
- A assinatura no CI usa `find -print0` porque os nomes têm espaço ("Monza VCS3").
- Os testes de medição ficam em `engine/measure/` e a tabela é regenerada pelo `monza_medicoes`.
- Não há compilador C++ no Windows. Para protótipos numéricos há Python 3.13 com numpy e scipy (rodar com `python -I`). O REPL em JavaScript para scripts com mais de 30 s.
