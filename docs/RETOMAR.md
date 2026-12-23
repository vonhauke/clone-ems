# Monza — como retomar o projeto

Atualizado em 2026-12-23, com as etapas 1 a 7 confirmadas por escuta. A etapa 8 (interface) está em andamento: painel do VCS3 aprovado, painel do AKS escrito mas **nunca compilado**, e o **CI do GitHub está bloqueado por cota** (ver seção 13). Este arquivo é o único documento necessário para retomar: ele aponta para os outros. Se a conversa cair, abra o Claude Code em `C:\Users\pedro\clone-ems` e diga: "leia docs/RETOMAR.md e continue".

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
| 5 | Envelope (trapézio) e reverb de mola | **Pronta e confirmada por escuta** (80/80 alvos; VCS3 e AKS, 16–18/12) |
| 6 | Entradas externas (sidechain), CV, MIDI (**Sonnet**, pelo plano) **Pronta e confirmada por escuta** (20/12): MIDI (commit `5997b8b`) e entradas externas pelo Sidechain |
| 7 | KS: teclado de 30 notas e sequenciador | **Pronta e confirmada por escuta** (20 e 21/12, AKS; commit `ce04b7b`: pads Record/Play/Stop momentâneos). Teclado, transposição, gravar/tocar e envelope pelo KS, tudo pelo clipe MIDI do Live com "KS: MIDI plays the keys" On |
| 8 | Interface: painéis do VCS3, do Synthi AKS e tampa do KS | **Em andamento.** Painel do **VCS3** pronto e aprovado por Pedro no Live (`plugin/src/Vcs3Panel.cpp`, commit `d227fe4`: matriz de 520 de largura, madeira procedural com veio reto de teca, janela 720×852 redimensionável com proporção fixa). **Lição:** quando um print não mostra a mudança, conferir primeiro se o artefato novo foi instalado (data do `ls -l` em `/Library/Audio/Plug-Ins/VST3`) e se o plugin foi recarregado na trilha. **Próximo:** painel do AKS com a tampa do KS (teclado, pads, sequenciador), reaproveitando `Knob`, `MeterView`, `Stick` e `MatrixGrid`. O AKS ainda usa a janela provisória (`MatrixEditor`) na `main`. **Painel do AKS escrito, não compilado e não visto:** está na branch `aks-panel` (commit `b5724f9`: `plugin/src/AksPanel.cpp/.h`, `plugin/CMakeLists.txt` e `createEditor()` com `#if MONZA_PANEL_VCS3 / MONZA_PANEL_AKS`). Estilo decidido por Pedro ("siga sua sugestão"): maleta de plástico escuro, janela 1200×1440 em proporção fixa, 36 botões com tampas coloridas, tampa do KS embaixo (pads, ajustes, status, barra de posição, teclado de 30 notas). Não copiei os acréscimos do exemplar nº 4355. Faltam de propósito Mute, Mains, Portamento e sync depth (não há parâmetros). **Não juntar `aks-panel` na `main` antes de o CI passar e Pedro aprovar a janela.** Provável: erros de compilação no primeiro build (≈600 linhas escritas sem compilador) |
| 9 | Presets, ajuste fino, otimização de CPU | |

## 5. Mapa do repositório
- `CMakeLists.txt`: raiz. Opções `MONZA_BUILD_PLUGIN` e `MONZA_BUILD_TESTS`. `enable_testing()` fica aqui.
- `engine/`: motor sem JUCE.
  - `include/monza/` (cabeçalhos) e `src/`: `matrix`, `vco`, `noise`, `filter`, `ring_mod`, `envelope`, `spring_reverb`, `output_channel`, `input_amp`, `meter`, `oversampler`, `engine`, `version`. Chaves de tolerância em `tolerance.h` (`tolkey`).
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
- **Envelope (`Envelope`):** fases Off → Attack → On → Decay; apertar vai ao ataque a partir da tensão atual e segura em cheio enquanto apertado. Trapézio +3 V (desligado) a −3 V (ligado). Attack 2 ms·500^(botão/10); On 5 s × curva log (2,5 s ao reciclar); Decay pela tabela de 11 pontos do iVCS3 (0,0034 s … 20 s) × 2^(CV/0,4 V); Off por RC (10 ms em 0, ~0,5 s em 5, infinito a partir de ~6,6, não recicla). Modulador: ganho 1,6, vazamento 3·10⁻⁴, curvatura 0,04/V, limite ±3 V.
- **Reverb (`SpringReverb`):** duas molas (25 e 30 ms) em laço com 24 allpass (a = −0,55), perda de 3,5 kHz, realimentação 0,90, tanque a ~24 kHz. Mix: seco até 2, linear até 10 (só molhado), CV de −2 V a +2 V. Ceifa simétrica em ±3 V.
- **Ligações no motor:** filtro e anel leem as colunas da amostra anterior (H, N; E, F) e viram "ondas" `WFilter` e `WRing` com pots de nível log de 5K, como os osciladores.
- **Matriz, layout Synthi/Mk2 (padrão).** Linhas: 1 Out 1, 2 Out 2, 3 Osc 1, 4 Osc 2, 5 Osc 3 quadrada, 6 Osc 3 triângulo, 7 Ruído, 8 In 1, 9 In 2, 10 Filtro, 11 Trapézio, 12 Sinal do envelope, 13 Anel, 14 Reverb, 15 Stick X, 16 Stick Y. Colunas: A Out 1, B Medidor, C Out 2, D Entrada do envelope, E Anel A, F Anel B, G Entrada do reverb, H Entrada do filtro, I Osc 1 f, J Osc 2 f, K Osc 3 f, L Decay, M Mix do reverb, N Filtro f, O Nível Out 1, P Nível Out 2. Envelope e reverb agora têm fonte (etapa 5).
- **Estado do plugin:** knobs no APVTS; matriz salva como texto de 256 caracteres; semente da tolerância como propriedade.

## 8. Estado atual (etapas 1 a 7 confirmadas por escuta)
- **Janela do plugin:** abre em 1000 x 700 (antes 1300 x 760), aprovada por Pedro em 20/12; grade de matriz ~metade da largura, controles em duas colunas, faixa do teclado do KS embaixo.
- **ETAPA 7, KS (confirmada por escuta em 21/12; build `ce04b7b`).** Decisões de Pedro (20/12): (1) relógio **sincronizado ao tempo do Live desde o começo** (parâmetro "KS clock": Free (knob) / Host tempo, padrão Host; passo 1/4, 1/8, 1/16 padrão, 1/32); (2) **manter o caminho MIDI atual** (nota -> linha 16, Note On -> envelope); o KS é um extra.
  - `engine/include/monza/key_sequencer.h` + `src/key_sequencer.cpp`: `KeySequencer`. Teclado de 30 teclas (pilha, última tecla vence; a memória curta segue a tecla ainda segurada); memória circular de 256 passos (nota + bit de gatilho); **RECORD limpa a memória e ESPERA a primeira tecla**, depois cada passo grava a tecla segurada (vazio se nenhuma; o gatilho é 1 no primeiro passo de cada toque); **PLAY pula os passos vazios** (as pausas somem, as notas mantêm o comprimento), em loop; RANDOM (enquanto seguro, sorteia uma tecla por passo); transposição +1/+2/+4/+7 (soma de semitons, máx. 14); chave Realtime/Sequencer; gate: cai nos primeiros 15% do passo quando o bit de gatilho é 1 (para o envelope atacar de novo); chave "KS envelope trigger".
  - Engine: `EngineParams` ganhou `ksClockSeconds, ksSequencerOut, ksTrigger, ksSpread, ksBaseNote, ksTranspose`; `ksKeyDown/Up, ksRandom, ksRecord, ksPlay, ksStop`, `keySequencer()`. O pitch do KS **soma na linha 16** como o MIDI (mesma compensação da resistência da fonte): `oitavas = (baseNote + semitons - 60)/12 * (0,5 + spread/10)`, então Pitch Spread 5 = 12 teclas por oitava, 10 = 1,5x. O gate do KS faz OR com o botão Attack e com o MIDI. O KS só controla o pitch enquanto uma tecla está segura (ou a sequência toca com "output: sequencer"); fora disso vale o MIDI.
  - Plugin: parâmetros `ks_clock` (knob 0..10: 1,2 s a 20 ms, exponencial), `ks_sync`, `ks_div`, `ks_seq_out`, `ks_trigger` (padrão On), `ks_spread` (5), `ks_base` (nota MIDI da tecla mais baixa, 48 = C2 do Live), `ks_midi` ("MIDI plays the keys": as notas base..base+29 tocam as teclas do KS e podem ser gravadas), pads `ks_record, ks_play, ks_stop, ks_random, ks_t1, ks_t2, ks_t4, ks_t7` (chaves liga/desliga: Record/Play/Stop agem na subida; Random e transposição são níveis). Teclado de mouse de 30 teclas na faixa de baixo (`KsKeys`), com o texto "KS: idle/recording/playing, step N". Tempo do host lido pelo `getPlayHead()`.
  - **Roteiro de escuta da etapa 7** (base: tabela base de sempre, Output 1 e 2 level 5, Osc 1 sine level 10, Osc 1 frequency 6, Joystick range Y 0; pinos: linha 3 x A e C, linha 16 x I; Live a 120 bpm = 0,125 s por passo; tecla 1 = nota 48 = C2 do Live): (1) teclas: 1ª = C 130,5 Hz; 13ª = C 261,0; 25ª = C 522,0; 8ª = G 195,5; ao soltar volta a 261 Hz (o KS não prende a nota); (2) transposição: segurando a 1ª, +7 -> 195,5 Hz, +1 -> ~138,3, todas (+14) -> ~292,3; (3) gravar e tocar: KS output sequencer On; ligar Record (texto "recording"); tocar 1ª, 5ª, 8ª cerca de 0,5 s cada; ligar Play: loop C 130,5 -> E 164,4 -> G 195,5 sem as pausas; Stop; (4) envelope: linha 3 x D, linha 12 x A e C, linha 16 x I, Envelope signal level 10, attack 2: tecla abre o som; na reprodução cada nota nova reabre o envelope; com "KS envelope trigger" Off não abre; (5) opcional: ligar "KS: MIDI plays the keys" e tocar as notas 48..77 por MIDI.
  - **Lição da escuta do KS (21/12):** os testes 3 e 4 falharam primeiro porque Pedro esqueceu **Osc 1 sine level = 10** (sem fonte de som o Meter e o Tuner ficam em 0) e porque os pads Record/Play/Stop ficavam travados em On (a ação é na borda de subida). Correção: os pads agora voltam a Off sozinhos (timer de 20 Hz no `PluginProcessor`). Roteiro que funcionou: tabela base + Osc 1 sine level 10, Osc 1 frequency 6, Envelope signal level 10, Envelope attack 2, Joystick range Y 0, KS output: sequencer On, KS: MIDI plays the keys On; pinos linha 3 x D, linha 12 x A e C, linha 16 x I; Live parado, clicar Record, tocar o clipe MIDI (G3, D#3, G#3 = notas 67, 63, 68), parar o Live, clicar Play. Com KS envelope trigger Off o envelope não abre na reprodução. O texto "KS: idle" com tudo parado é o esperado.
- **Suposições do KS (para pendencias.md):** o fator de Pitch Spread (0,5 + knob/10) e o tempo do clock (curva exponencial) são palpites; o gatilho cai 15% do passo; o KS não prende a nota depois de soltar. O erro "RANDOM sorteia o código de skip" (1 chance em 32) do original não é modelado.
- **KS, pendências resolvidas em 21/12 (commit `2064d31`, falta a escuta):** (1) **Dinâmica** (manual de serviço p.44): seguidor com diodo e capacitor, só em tempo real (não é gravada); velocity MIDI, ou a altura do clique na tecla do mouse (0,3 em cima, 1,0 embaixo); decai com constante de 0,35 s (**suposição**). (2) **KS output to Input 1 (pitch) and 2 (dynamic)** (parâmetro `ks_to_inputs`, padrão Off): pitch na linha 8 e dinâmica na linha 9, passando pelos potenciômetros Input level, que os escalam (Handbook). Pitch: uma oitava do Osc 1 por 12 semitons com Input level 10; dinâmica 0..2,5 V (**suposição**). A entrada Sidechain continua somando nas mesmas linhas. (3) **Barra de posição** dos 256 passos na janela (verde = tocando, vermelho = gravando). (4) **KS clock** ganhou a opção "Host tempo, Play at bar": o Play espera o próximo compasso do Live (precisão de um bloco de áudio; sem o Live tocando, começa na hora). Teste novo no motor: `engine: KS pitch and dynamic reach the Input 1 and Input 2 rows`.
- **Roteiro de escuta das novidades do KS:** base = tabela base com Osc 1 sine level 10, Osc 1 frequency 6, Joystick range Y 0. (a) Pino linha 3 × A e C, linha 8 × I, **KS output to Input** On, **Input 1 level 10**: tocar a 13ª tecla dá C 261 Hz mais uma oitava de afinação, ou seja, a nota segue o teclado como na linha 16; com Input 1 level 5 o intervalo encolhe. (b) Pino linha 3 × A e C, linha 9 × coluna N (Filt f) com Filter level 10 e Filter response 4: Input 2 level 10, tocar uma tecla com força (clique embaixo) abre o filtro e ele fecha em ~1 s. (c) **Play at bar**: KS clock "Host tempo, Play at bar", Live tocando; gravar algumas notas e clicar Play: a reprodução começa no próximo compasso. (d) A barra sob o texto "KS:" anda durante a gravação e a reprodução.
- **Etapa 6, MIDI (confirmada em 19/12):** a nota MIDI soma na **linha 16 (Stick Y)**: Dó central (60) = 0 V, 1 oitava = 1 oitava do Osc 1 na coluna do oscilador (EMF `oct * 0,32 V * (1 + rs/12,7 k)`, compensando a resistência da fonte da linha 16, então vale com qualquer Joystick range Y). Última nota tem prioridade; o pitch fica na última nota depois de soltar. **Note On/Off dispara o envelope** como o botão Attack (OR com o botão). Eventos com precisão de amostra. Testes no Live: C2 130,5 Hz, G3 391,1 Hz, C4 522,0 Hz (dial 6 = 261,0 Hz); envelope, prioridade e joystick+MIDI OK. **Erro corrigido no caminho:** a primeira versão dividia por `kPinReference` duas vezes e subia 1,24 oitava por oitava (commit `24ecedb`, corrigido em `5997b8b`); o teste do motor agora cobre range 0, 5 e 10. **Lição de processo:** reinstalar o artefato do build novo (apagar a pasta antiga em Downloads) e carregar o plugin de novo; o Rescan sozinho não troca o plugin.
- **Entradas externas (confirmadas em 20/12):** o áudio de outra pista, escolhida no seletor Sidechain do Live (Gain 0 dB, Mix 100 %), chega em Input 1 e 2 (linhas 8 e 9) e passa pela matriz; teste feito no VCS3 com Input 1 level 5 e pino linha 8 × A e C. Dica: pôr a pista fonte em "Sends Only" para só ouvir pelo Monza.
- Último CI (commit `4eb8438`): engine e macOS verdes; **80 de 80** alvos de fábrica passam (`docs/medicoes.md`), 23 deles do envelope e do reverb. (O Windows ainda rodava quando isto foi escrito.)
- **Envelope (`Envelope`)** e **reverb (`SpringReverb`)** novos. Decisões e suposições em `docs/pendencias.md`, seção "Etapa 5".
- Parâmetros novos: Envelope attack / on / decay / off (padrões 1, 3, 5 e 10), Envelope signal level (linha 12), Envelope trapezoid level (linha 11), Envelope attack (botão, liga/desliga: ligado = apertado), Reverb mix (começa a subir em 2), Reverb level (linha 14). As linhas 11, 12 e 14 da matriz passaram a ter fonte.
- **Escuta da etapa 5 concluída (16 a 18/12, VCS3 e AKS): todos os testes bateram.** Os testes 1 a 8 do roteiro abaixo passaram; Pedro relatou "tudo certinho" sem prints dos testes 1, 2, 4, 6, 7 e 8. **Mola:** em 17/12 Pedro achou a mola "fraquinha" (cansado, sem referência); em 18/12, ouvindo com fone profissional e atenção, confirmou que **está tudo certo**, então as constantes de `spring_reverb.h` ficam como estão (proposta de +6 dB, mais densidade e mais brilho foi descartada). O botão Attack é um liga/desliga: **ligar = apertar**, e precisa ficar On para o envelope abrir; o plugin ainda não lê MIDI (etapa 6). Valores reais do plugin ao abrir: Osc 1/2/3 frequency 5, Output levels 0, Joystick range X e Y 10.
  1. **Envelope como volume:** Osc 1 sine level 10. Linha 3 (Osc 1) × coluna D (Env in); linha 12 (Env sig) × colunas A e C; Envelope signal level 10. Em Envelope: Attack 2, On 3, Decay 5, Off 10. Ligar o botão: o som sobe em ~7 ms e fica em cheio. Desligar: segura ~0,17 s e some em ~1,6 s. Ligar e desligar logo em seguida dá um "toc" curto com cauda. Sem apertar nada o som é quase mudo.
  2. **Re-disparo:** com o patch do teste 1, desligar o botão (a descida começa) e ligar de novo no meio: o som volta a subir **a partir do nível em que estava**, sem voltar a zero.
  3. **Trapézio como CV:** tirar os pinos da linha 12. Osc 1 sine level 10; linha 3 × coluna A; linha 11 (Trapezoid) × coluna I (Osc 1 f); Envelope trapezoid level 5. Parado, o Tuner mostra ~500 Hz (trapézio em +3 V). Ligar o botão: a nota cai para ~140 Hz em ~7 ms. Desligar: sobe de volta em ~1,6 s.
  4. **Recicla sozinho:** mesmo patch do teste 3, Envelope Attack 6, On 2, Decay 5, Off 3. Com o botão desligado a nota fica subindo e descendo sozinha, a cada ~2 s. Off em 7 ou mais: para de repetir (acima de ~6,6 o tempo de Off vira infinito; em 10 também não recicla).
  5. **Repetição rápida (trapézio direto na saída):** tudo em 0 e sem pinos, menos Output 1 level 3 e Output 2 level 3 (baixe o volume do Live antes: o trapézio é bem mais forte que o seno). Envelope attack 0, on 0, decay 0, off 0, **Envelope trapezoid level 10**, Envelope signal level 0, botão Off. Dois pinos brancos na **linha 11 (Trapezoid)**, colunas A e C. Esperado (confirmado em 16/12, VCS3 e AKS): Tuner **C, 65,0 Hz** (~11 cents abaixo; o motor mede 64,7 Hz), Spectrum com picos em 65, 130, 196, 260, 325 Hz… (todos os harmônicos, porque o trapézio é assimétrico). **Atenção à numeração do Live:** o Dó central (261,6 Hz) é C3, então 65,4 Hz é **C1** no Live (C2 na notação científica). Quando o trapézio modula o Osc 1 (linha 11 × coluna I), o Tuner **não** mostra 65 Hz: mostra a nota média, e os 65 Hz aparecem só como espaçamento das bandas laterais no Spectrum.
  6. **Decay por CV:** com o teste 1, linha 15 (Stick X) × coluna L (Decay), Joystick range X 10. Joystick X em 0,25 dobra o tempo do decay (~3 s); em −0,25 ele cai pela metade (~0,8 s). Em 1 passa de 20 s. (0,4 V por oitava de tempo.)
  7. **Reverb:** tirar os pinos. Osc 1 sine level 10, linha 3 × coluna D, Env: Attack 0, On 0, Decay 3, Off 10, linha 12 × coluna G (Rev in), linha 14 (Reverb) × colunas A e C, Envelope signal level 10, Reverb level 10. Ligar e desligar o botão logo em seguida (um "toc"). Reverb mix 0 e 2: só o toc, seco. Mix 5: toc com cauda de mola. Mix 10: só a mola ("boing" metálico de ~1,5 s, sem o toc seco).
  8. **Mix por CV:** com o teste 7 e Mix 2, linha 15 (Stick X) × coluna M (Rev mix): Joystick X de 0 até 1 faz a cauda aparecer (mix de ~37 % em 1).
  9. Anotar: estalos, aliasing, CPU do Live, e **como soa a mola** (brilho, densidade, se parece com uma mola de verdade).

### Etapa 4 (arquivada, confirmada na escuta de 14–15/12)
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
0. **Primeiro (decisão de Pedro, 24/12):** o que fazer com o bloqueio do GitHub Actions (seção 13). Sem CI não há build, então o painel do AKS não pode ser compilado nem testado.
1. Pedro faz a escuta das novidades do KS (roteiro "Roteiro de escuta das novidades do KS" acima) e responde; corrigir o que ele apontar. Depois: registrar a etapa 7 em `pendencias.md` e `medicoes.md` (o KS não tem alvo de fábrica na tabela; a lógica é coberta por `test_key_sequencer.cpp`), medir aliasing e CPU do filtro no CI, e então a etapa 8 (interface: painéis do VCS3, do AKS e tampa do KS; **Sonnet** pelo plano). Fotos dos painéis: Pedro indicou a pasta `C:\Users\pedro\OneDrive\Documentos\Claude\Claude_Apps\Clones_Sintetizadores\EMS` (VCS3: `EMS-Synthi-VCS3-Putney-SN254-*.avif`, `EMS-VCS3-Synthesizer-SN1024-Cover-2.avif`, `EMS_VCS_3_Putney_and_Cricklewood_194_27.avif`; AKS: `EMSSynthiAKSMk1_9792.avif`, `EMSSynthiAKSsn4355_*.avif`, `EMS_Synthi_AKS_JL_06.jpg`; esquemas e manuais na mesma pasta). Lembrar: não copiar os acréscimos do Synthi AKS nº 4355; manuais e fotos ficam fora do Git.
2. Medir aliasing e CPU do filtro (roda a 4×; o plano admitia 8×).
3. Etapa 6 (entradas externas, joystick, CV, MIDI). Sonnet. O gatilho do envelope pelo teclado/MIDI já tem gancho: `Engine::setExternalGate(bool)`.
4. Pendências que podem voltar à pauta: filtro pós-1974 (5º polo, 24 dB), deriva térmica, pluginval no CI, CPU, polaridade normal do trapézio como opção.

## 13. Bloqueio do GitHub Actions (23/12/2026)
- Todos os jobs do commit `cf4c637` falharam sem começar, com a mensagem: "The job was not started because recent account payments have failed or your spending limit needs to be increased" (Settings > Billing & plans). **Não é erro de código.** Pedro disse que o crédito só volta no ano que vem.
- Pedro foi informado do uso (estimativa minha, a partir das durações dos 44 runs; **não** li a página de cobrança): ≈ **2200 minutos cobrados em 11 dias**, acima dos 2000 min/mês do plano gratuito para repositório privado. Por dia: 13/12 ≈550, 14–15/12 ≈480, 17–18/12 ≈230, 19/12 ≈54, 20/12 ≈370, 21/12 ≈420, 22–23/12 ≈90.
- Por que gastou: cada push (de qualquer branch, inclusive commit só de documentação) roda 3 jobs. Windows custa 2× e leva 10 a 16 min (compila o JUCE do zero): ≈1058 min cobrados. macOS custa 10× por minuto: ≈1070 min cobrados. Linux 1×.
- Opções apresentadas, **Pedro decide amanhã (24/12)** e pediu para não fazer nada por enquanto: (1) compilar no próprio Mac (eu escrevo o passo a passo: Xcode Command Line Tools + CMake); (2) quando houver cota, reduzir builds: ignorar `docs/**`, rodar o Windows só sob demanda, cache do JUCE; (3) tornar o repositório público (Actions grátis, mas publica o código; só com pedido dele); (4) pagar minutos extras com teto de gasto baixo.
- **Não mexer no workflow, na visibilidade do repositório nem disparar builds sem ele decidir.** Evitar pushes desnecessários enquanto o CI estiver bloqueado.

## 12. Dicas técnicas do ambiente
- O CI leva alguns minutos. Acompanhar com `gh run list` / `gh run view`.
- O runner `macos-14` não funciona neste repositório privado; usar `macos-latest`.
- A assinatura no CI usa `find -print0` porque os nomes têm espaço ("Monza VCS3").
- Os testes de medição ficam em `engine/measure/` e a tabela é regenerada pelo `monza_medicoes`.
- Não há compilador C++ no Windows. Para protótipos numéricos há Python 3.13 com numpy e scipy (rodar com `python -I`). O REPL em JavaScript para scripts com mais de 30 s.
