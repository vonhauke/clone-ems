# Pesquisa — Monza VCS3 / Monza AKS

Data: 2026-12-12 · Referência: VCS3 Mk2 ("Synthi VCS3 II", 1973) = placas A, B, C do Synthi A/AKS.

## 0. Como ler

Cada afirmação tem uma etiqueta:

- **[DOC]** documentado; vem com arquivo e página (PDF = número de página do arquivo PDF; "imp." = número impresso na página).
- **[DEDUZIDO]** não está escrito em lugar nenhum, mas decorre de um documento por conta ou lógica. Diz-se qual.
- **[SUPOSIÇÃO]** palpite meu ou de uma fonte secundária, sem prova.
- **[NÃO REVERIFICADO]** vem do `pesquisa-base.md` (que é uma síntese) e eu não consegui conferir no original nesta sessão.

### O que eu conferi diretamente
- `EMS SM.pdf` e `13c5a8.pdf` (texto completo; as páginas de especificação e 6 esquemas vistos como imagem: filtro, Osc 1, Osc 2, canais de saída, reverb).
- `EMSVCS3-UserManual.pdf` (Putney, só imagem): páginas 5 e 6 vistas como imagem (especificação e tabelas de dial).
- `EMSSynthi-EducationalHandbook.pdf`: especificações, patching, capítulo do KS (texto).
- `Giordani_Petrolati.pdf` (artigo do iVCS3): lido, exceto o trecho sobre filtro/mola.
- Texto do manual de serviço do KS (`ems-synthi-aks-circuit-diagrams-and-service-manual.pdf`): só o trecho do relógio e da memória.

### O que eu NÃO consegui conferir
- Os artigos acadêmicos (Civolani e Fontana 2008, Fontana e Civolani 2010, Zambon e Fontana 2011, Hoffmann-Burchardi 2009): tentei por web; core.ac.uk deu 403, dafx.de deu conexão caída, o servidor do DAFx-09 não existe mais. **Pendente**: precisamos do PDF salvo em `docs/fontes/` (você pode baixar no navegador) antes da etapa 4.
- O repositório LeSyntheV5: não tenho a URL exata; a licença CC BY-NC e o conteúdo são os do `pesquisa-base.md` **[NÃO REVERIFICADO]**.
- Manual do Synthi (`EMSSynthi-UsersManual.pdf`) e a maior parte das páginas do manual do VCS3: só imagem, não lidas.
- Fotos (avif/jpg): não vistas nesta etapa. Serão estudadas na etapa 8.
- Esquemas de Osc 3, ruído/medidor, envelope, anel, entradas, fonte: vi o texto transcrito no `pesquisa-base.md`, **não** as imagens. Os valores deles são **[NÃO REVERIFICADO]** até a etapa que usar cada bloco; eu os conferirei antes de codificar cada bloco.

---

## 1. Erros de transcrição e valores suspeitos (conferidos)

| # | Onde | Problema | Resolução |
|---|------|----------|-----------|
| 1 | `pesquisa-base.md`, tabela do dial, Osc 1/2, dial 2 | Dizia **4,7 Hz** | **4,1 Hz** (`EMSVCS3-UserManual.pdf` PDF p.5, imagem). A série é geométrica (×2,83 por divisão): 11,6/2,83 = 4,1. Erro de OCR. **Corrigido.** |
| 2 | Esquema do filtro (`13c5a8.pdf` PDF p.17) | O resistor de 1 MΩ aparece rotulado "R238", mas o Osc 2 também tem R238 (36K) | É **R288** (o `EMS SM.pdf`, seção Filter/Oscillator, diz "R288 = 1 megohm stops Filter latching-up"). Erro de leitura da digitalização. |
| 3 | R305 (Osc 1 = 47 Ω; canal 2 = 56K) e C81 (reverb = 470 pF; canal 1 = 10 pF) | Designadores repetidos | Estão **repetidos no próprio original** (PDF p.11, 13, 23). Não é erro de transcrição; não afeta o modelo. |
| 4 | Presets do anel, base vs. SM | A base atribui PR8/PR11 ao 2º harmônico e PR9/PR10 à fundamental | O `EMS SM.pdf` (Ring Modulator) diz: PR9 = 2º harmônico e PR10 = fundamental (entrada A); PR8 = 2º harmônico e PR11 = fundamental (entrada B). Só importa se modelarmos o ajuste de fábrica. |
| 5 | `13c5a8.pdf` PDF p.6 | "Control output: **15** V dc max into 10K" | Contradiz a PDF p.7 e o Handbook (±5 V dc into 10K). Quase certo que é erro de datilografia da própria EMS. Usar ±5 V. |
| 6 | Rejeição do anel ("−60 dB" no seu prompt) | Parece incompatível com "10 mVpp a 1,5 Vpp" (que dá −43,5 dB) | Ver §3, item "Anel". **Pergunta nº 2.** |

---

## 2. Documentado por bloco

### 2.1 Alimentação
- +12 V (PR2) e −9 V (PR1), ±0,1 V; o −9 V é derivado do +12 V; ruído/ronco <5 mV. [DOC] `EMS SM.pdf` (Power Supply); `13c5a8.pdf` PDF p.10.
- Nível de saturação de cada estágio depende desses trilhos. [DEDUZIDO]

### 2.2 Matriz
- Linhas 1–16 = fontes (PB1–PB16); colunas A–P = destinos (PB17–PB32). [DOC, via esquemas] `13c5a8.pdf` PDF p.11 (PB1/PB2 saem dos canais; PB17 entra no canal 1; PB19 no canal 2), p.13 (PB23=G=reverb), p.17 (PB24=H, PB30=N), p.23 (PB25=I, PB3=Osc 1), p.25 (PB26=J, PB4=Osc 2).
- Concorda com o Handbook: Osc 1 = "3, I"; Osc 2 = "4, J"; Osc 3 = "5, 6, K"; filtro = "10, H, N"; anel = "13, E, F"; envelope = "11, 12, D, L"; reverb = "14, G, M"; amplificadores de saída = "1, 2, A, C, O, P"; teclado = "8, 9, 16"; entradas = "8, 9". [DOC] Handbook PDF p.14–17.
- **Layout do Mk2 = layout do Synthi (A = saída 1, B = medidor, C = saída 2; linhas 1–2 = saídas).** [DEDUZIDO] do manual de serviço (a fase Mk2) + Handbook. **Nenhuma foto de matriz de VCS3 Mk2 confirma.** Deixar o mapa em uma tabela de dados.
- Pino branco 2k7 5 %, vermelho 2k7 1–2 %, verde atenuador; entradas 10 kΩ; saídas 300 Ω a 3 kΩ conforme o knob de nível. [NÃO REVERIFICADO] (manual do VCS3). O 2k7 é confirmado indiretamente: "Voltage control sensitivity (include 2.7 Kohm patch pin resistor) = 0.32 V/octave" [DOC] `EMSVCS3-UserManual.pdf` PDF p.5.
- Valor do pino verde: **não documentado** (o iVCS3 usa ganho 0,66, só citado). [SUPOSIÇÃO]
- Modelo "média ponderada" (pinos na mesma coluna carregam uns aos outros): Hinton, via base. [NÃO REVERIFICADO] Coerente com entradas de 10 kΩ ao terra. [DEDUZIDO]
- **Os patches do manual do Putney estão no layout Mk1** (linhas 1–4 diferentes). Os presets deles só valem direto no modo Mk1. [DEDUZIDO] de `pesquisa-base.md` §14.11; o manual tem cerca de 14 folhas de patch (PDF p.33–46 do `EMSVCS3-UserManual.pdf`, vistas só como miniaturas).

### 2.3 Osciladores 1 e 2
| Item | Valor | Fonte |
|---|---|---|
| Escala | 0,32 V/oit (incluindo o pino de 2k7) | `EMSVCS3-UserManual.pdf` PDF p.5; `13c5a8.pdf` PDF p.6 |
| Dial | 1,5 oitava (±2 %) por divisão | UserManual PDF p.5 |
| Tabela (Hz), dial 0..10 | (0,6) 1,7 **4,1** 11,6 32,7 92,5 261,6 740 2093 5920 (16750) | UserManual PDF p.5 |
| Calibração de fábrica | dial 6 = 261 Hz; dial 8 = 2088 Hz (±1 divisão); dial 10 ≥ 10 kHz | `EMS SM.pdf` Osc 1 e 2 |
| Rastreio Osc 1 × 2 | 261 Hz a ~2 kHz, no máximo 3 batimentos/s | `EMS SM.pdf` Osc 2 (Tracking, Faults) |
| Par casado exponencial | 2C746 (Q59/Q60; Q74/Q75) | PDF p.23, p.25 |
| Capacitor do integrador | C59 = C65 = 15 nF | PDF p.23, p.25 (imagem) |
| PR20 (100 Ω) "tracking preset" só no Osc 2 | | PDF p.25 |
| Formas Osc 1 | seno + rampa, Shape ajusta a senoide; rampa não ajustável | `EMS SM.pdf` Osc 1 |
| Formas Osc 2 | pulso + triângulo/rampa; "Osc 2 e 3 não são simétricos em torno de 0 V" | `EMS SM.pdf` Osc 2 |
| Revisão | "R225 era 12K, R227 era 15K — 2.8.72" | PDF p.25 (imagem) |

**Níveis: três versões incompatíveis** (ver §3).

### 2.4 Oscilador 3
- 0,26 V/oit; dial 0 período >20 s; dial 8 = 63 Hz; dial 10 = 500 Hz. [DOC] `EMS SM.pdf` Osc 3.
- Tabela (Hz) do manual do VCS3: 0,015 · 0,043 · 0,122 · 0,344 · 0,975 · 2,76 · 7,82 · 22,2 · 62,5 · 177 · 500; "o extremo baixo varia de unidade". [DOC] UserManual PDF p.6.
- Exponencial com 2N5172 comuns, sem par casado; capacitor 1 µF; saídas em PB5 e PB6. [NÃO REVERIFICADO] (esquema PDF p.27 só em texto).
- Instabilidade (C70 330 pF → 1 nF): Osc 3 vaza para o Osc 2 e, menos, o Osc 1. [DOC] `EMS SM.pdf` Osc 3, Faults.

### 2.5 Ruído
≈3 Vpp com Colour em 5 [DOC] `EMS SM.pdf` Noise; diodo selecionado por ouvido ("sem estalos"); rede Colour passiva. Detalhes do esquema [NÃO REVERIFICADO].

### 2.6 Filtro/oscilador
- Escada de 14 diodos 1N4148, 4 capacitores 0,1 µF, JFET de realimentação 2N5163 (Q26), amplificador de saída diferencial. Versão pré-1974 (4 capacitores). [DOC] PDF p.17 (imagem; C33–C36 = 0,1 µF visíveis).
- Spec: 5 Hz–10 kHz no dial, **12 dB/oit na primeira oitava e 18 dB/oit depois**, Q até 20, 0,2 V/oit. [DOC] UserManual PDF p.6; `13c5a8.pdf` PDF p.6.
- Fábrica: auto-oscila só com Response acima de 5; ≈1,5 Vpp quase senoidal; Frequency 5 = 261 Hz; faixa ~10 Hz–12 kHz; ruído <5 mV sem oscilar. [DOC] `EMS SM.pdf` Filter.
- Pós-1974: capacitor extra ("5º polo"). [NÃO REVERIFICADO] (nota de montador, `DSO-EMS Synthi A Clone`: "a mod acrescenta um 5º polo… padrão em Synthis depois de 1974"). **Valor 100 Ω + 0,1 µF: [NÃO REVERIFICADO].**
- Slew do CV do filtro (C31 10 µF, C54 10 nF no somador): existe no esquema [DOC] PDF p.17; constante de tempo **não calculada ainda**.

### 2.7 Modulador em anel
- Célula de Gilbert a transistores: TAB101 + par 2C746. [NÃO REVERIFICADO] (esquema PDF p.19 só em texto). O `EMS SM.pdf` confirma "matched pair BC169C or TAB101… 2C746 used on later models".
- Entrada máx. 1,5 Vpp; saída máx. 6 Vpp. [DOC] UserManual PDF p.6; `13c5a8.pdf` PDF p.6.
- Rejeição: ver §3.
- A entrada A deriva com a temperatura, a B não. [DOC] `EMS SM.pdf` Ring Modulator.
- "1,5 V ≈ 0,45 no medidor (senoide)". [DOC] UserManual PDF p.6.

### 2.8 Envelope (trapézio)
- Spec: Attack 2 ms–1 s; On 0–2,5 s; Decay 3 ms–15 s; Off 10 ms–5 s (+ posição Off = sem repique); decay 0,4 V/oit; repetição máx. 60 Hz; trapézio ±3 V. [DOC] `13c5a8.pdf` PDF p.7; UserManual PDF p.6.
- **No VCS3 o trapézio vai de −3 V (ON) a +3 V (OFF).** [DOC] UserManual PDF p.6. O "+4 V no Synthi" do seu prompt: **fonte não encontrada**. A base (§4) só cita "tecla de disparo especificada em +4 V". [NÃO REVERIFICADO]. **Pergunta nº 4.**
- Fábrica: PR12 → trapézio a ~90 % da frequência máxima (~65 Hz no Cloney) com tudo no mínimo; On máx. ≈5 s pelo botão (mín. 4 s; 2,5 s quando repica); Decay >15 s; repica com Off em 5, não repica acima de ~7; vazamento ≤5 mV; com o botão Attack, saída ≥ entrada. [DOC] `EMS SM.pdf` Envelope Shaper.
- R148 (10–18K) e Vp de Q45 (3,5–4,0 V) definem On/Off; Q48 = 2N5461 faz o VCA. [DOC] `EMS SM.pdf`; `13c5a8.pdf` PDF p.16.
- Comportamento de re-disparo (continua da tensão atual): [DOC] Giordani §8, figuras 10–12.
- Tabela do knob Decay medida (11 pontos, s): 0,007 · 0,010 · 0,028 · 0,116 · 0,425 · 1,6 · 4,4 · 7,5 · 9,5 · 11 · 15. [DOC] Giordani §10 (de um VCS3 de 1969; **de outra unidade, só serve de comparação**).

### 2.9 Reverb de mola
- Duas molas, atrasos 25 ms e 30 ms; tempo máx. >2 s; saída varia 10:1 com a frequência; realimentação acústica com alto-falantes internos; Mix controlado por tensão: −2 V = 0 %, +2 V = 100 %. [DOC] UserManual PDF p.6; `13c5a8.pdf` PDF p.7; Handbook PDF p.16.
- Esquema: amplificador de excitação com IC MFC6070, pré do captador com JFET Q9, mixer com JFET Q10 (2N5163). [DOC] PDF p.13 (imagem, valores conferidos).
- Fábrica: seco com Mix em 0, reverb crescente a partir de 2, ceifamento simétrico. [DOC] `EMS SM.pdf` Reverberation.
- **Resposta ao impulso da mola real: não existe medição.** Giordani cita "repetição de pulso de 59 ms" no iVCS3 (aparece na base, [NÃO REVERIFICADO]).

### 2.10 Canais de saída
- Por canal: filtro de tom de um knob (VR29/VR28, 10K lin), somador de CV, JFET 2N5163 (Q14/Q18) como atenuador, amplificador de 1 W (741 + saída de germânio), pan (VR32/VR31, 1K lin) só nas saídas de sinal. [DOC] PDF p.11 (imagem).
- Nível de CV: 15 dB/V. [DOC] `13c5a8.pdf` PDF p.7.
- Fábrica: nível 5.0.10.5 → ~1 Vpp; canais dentro de 20 %; ≥2,5 Vpp antes de ceifar; vazamento ≤5 mVpp; DC no alto-falante 1,8 V ±10 %. [DOC] `EMS SM.pdf` Output Channels.
- Saídas: 2 Vpp em 600 Ω (pan), 10 Vpp em 50 Ω (sem pan), ±5 V dc em 10 kΩ (sem pan, vão para PB1/PB2). [DOC] PDF p.7; Handbook PDF p.17.
- O jack de fone do canal 2, em posição "Trigger", dispara o envelope. [DOC] Handbook PDF p.17; PDF p.11 (imagem, "Env Trig").

### 2.11 Entradas
- Linha: ganho ≈ 2,1 (R159 100K / R307 47K); microfone ≈ 213. [NÃO REVERIFICADO] (esquema PDF p.21 só em texto). O ×2 é confirmado: "input channels have a voltage gain of 2" [DOC] UserManual PDF p.5.
- **CV externo por essas entradas: 0,16 V/oit** (porque o ganho é 2). [DOC] UserManual PDF p.5. O SOS ("dobrar") fica descartado.
- Sensibilidade: 1,8 V ef ou ±2,5 V dc em 50 kΩ (linha); 5 mV em 600 Ω (mic). [DOC] `13c5a8.pdf` PDF p.6; UserManual PDF p.6.
- Fábrica: linha 2 Vpp → 4 Vpp; mic 50 mV → 5 Vpp; offset DC ≤ ~200 mV. [DOC] `EMS SM.pdf` Input Channel Amplifiers (resumo na base).

### 2.12 Joystick e medidor
- Joystick: 2 × ±1,5 V dc. [DOC] `13c5a8.pdf` PDF p.7 e Handbook PDF p.16. **A afirmação da base de que "manuais do VCS3 e do Synthi dizem ±2 V" eu não consegui achar** (não estão em texto; páginas do manual não localizadas). Decisão sua: usar ±2 V e registrar. **Fica como parâmetro.**
- Medidor: ±1 V dc (modo controle); 4 Vpp (modo sinal); zero no centro. [DOC] `13c5a8.pdf` PDF p.7; `EMS SM.pdf` Meter.
- No modo controle, o medidor também mostra a posição do relógio do sequenciador do KS; um pino na coluna B tem prioridade. [DOC] Handbook PDF p.56.

### 2.13 KS (teclado e sequenciador do AKS)
- 30 contatos de toque; teclado gera: tensão de **pitch** (p), **dinâmica** (d, trapézio invertido, "quão forte foi tocado") e **gatilho** (t). [DOC] Handbook PDF p.55.
- Pitch entra pela **Input Amplifier 1 (linha 8)**; dinâmica pela **Input 2 (linha 9)**; pitch do sequenciador vai direto para a **linha 16**, que é a do joystick: **o Range vertical do joystick precisa estar em 0** [DOC] Handbook PDF p.55, 57, 59. Ou seja, a saída do sequenciador compartilha a linha 16 com o eixo vertical.
- O pitch é um **DAC de 5 bits**, 30 valores. Faixa total "cerca de 0,85 V" para 0,32 V/oit. Controles **KEYBOARD PITCH SPREAD** e **SEQUENCER PITCH SPREAD** (independentes). [DOC] Handbook PDF p.59.
- Contatos FIFTH/THIRD/TONE/SEMITONE transpõem a sequência em +7, +4, +2, +1 notas (em afinação cromática). [DOC] Handbook PDF p.55.
- Chave "Envelope Shaper" no teclado: REALTIME ou SEQUENCER (de onde vem o gatilho). Contato RANDOM. [DOC] Handbook PDF p.55–58.
- **Os "256 eventos" são 256 posições de tempo, não 256 notas**: memória de palavra de 6 bits (5 de nota + 1 de gatilho) × 256 posições, em registradores de deslocamento circulares; o relógio é dividido por 16 duas vezes (=256) para o medidor; posições vazias são puladas em alta velocidade ("skip") e o loop tem uma pequena pausa. [DOC] `ems-synthi-aks-circuit-diagrams-and-service-manual.pdf` (seção da memória/relógio); `13c5a8.pdf` PDF p.47–48. Consequência: a resolução temporal depende do botão SEQUENCE LENGTH.
- Gravação: toca RECORD → medidor volta a zero e **espera a primeira nota**; PLAY fecha o loop no instante em que é tocado ("toque PLAY logo após a última nota ou haverá uma pausa"); PLAY também reinicia; RECORD regrava. [DOC] Handbook PDF p.57–58.
- Tempo: "gravar em ~25 s; depois varia de 2 s a 4 min". [DOC] Handbook PDF p.58. **"700 ms a 100 s" (site da EMS) [NÃO REVERIFICADO]**; os dois são compatíveis só em parte.
- **Portamento: não existe em nenhum documento oficial da pasta.** A única menção é uma placa "Portamento" listada como modificação de painel em um clone (`DSO-EMS Synthi A Clone`, "Panel Mods"). **Pergunta nº 1.**
- Esquemas do KS (TTL 7400, MOS shift registers, "skip", random, dinâmica): lidos só por trechos. Para modelar a lógica exata ainda precisamos ler PDF p.35–56 de `13c5a8.pdf` com atenção (etapa 7).

---

## 3. Divergências entre fontes e a decisão proposta

| Tema | Valores | Proposta |
|---|---|---|
| **Nível Osc 1** | Manual Putney (Mk1): seno 3 Vpp, rampa 4 Vpp (PDF p.5). Handbook e manual de serviço: 2 Vpp. Fábrica: ≈1,5 Vpp. iVCS3: 3 Vpp / 4 Vpp. | **Alvo de teste = fábrica (1,5 Vpp)**; os outros ficam registrados. Parâmetro global "escala de nível". |
| **Níveis Osc 2** | Putney: quadrada 4, triângulo 3, rampa 6 Vpp. Handbook: quadrada 2, triângulo 1,5 (simétrico) a 3 (extremo), rampa 3 Vpp. Fábrica: pulso 2 Vpp, rampa 3,5 V. | Fábrica/Handbook (Mk2). Os números do Putney são ~2× os do Mk2: nota de Mk1. |
| **Níveis Osc 3** | Serviço: triângulo/serra 3 Vpp, quadrada 2 Vpp. Handbook: quadrada 4, triângulo 3, rampa 6. Fábrica: 6 e 5 Vpp. | Handbook + fábrica (6 Vpp na rampa). A tabela do serviço parece copiada do Osc 2. |
| **Anel: rejeição** | Putney: "5 mVpp (−60 dB)" com 1,5 Vpp em uma entrada. Serviço e Handbook: −50 dB com 1,5 V. Fábrica: ≤10 mVpp, "cerca de 60 dB". | **Os números são compatíveis só se lidos assim:** 5 mVpp = −49,5 dB em relação à *entrada* de 1,5 Vpp e = −61,6 dB em relação à *saída máxima* de 6 Vpp. 10 mVpp (limite de fábrica) = −43,5 dB (entrada) ou −55,6 dB (saída). **Proposta: modelar o vazamento em volts (típico 5 mVpp, máx. 10 mVpp com 1,5 Vpp de entrada), não "−60 dB".** |
| **Joystick** | ±1,5 V (serviço, Handbook); ±2 V (SOS e base) | ±2 V como parâmetro (sua decisão); registrar. |
| **Trapézio** | ±3 V (serviço, Putney). "−3 a +4 V" no Synthi (sem fonte). | ±3 V nos dois painéis (mesmo circuito). **Pergunta nº 4.** |
| **Envelope On/Decay** | Spec 2,5 s / 15 s. Fábrica ≥4 s (5 s) manual, 2,5 s repicando; Decay >15 s. SOS: 5 s e ~60 s. Giordani: Decay até 15 s. | Deixar o circuito decidir (R148, Vp de Q45, C46/C48); alvo = fábrica; "tolerância" cobre a variação entre unidades. |
| **Filtro: inclinação** | 12 dB na 1ª oitava, 18 depois (Putney); 18 dB/oit (serviço, Handbook); pós-74 24 dB (cinco polos) | Pré-74 padrão, pós-74 opção. |
| **Dial 8 de Osc 1/2** | 2093 Hz (manual) × 2088 Hz (fábrica) | 2088 Hz. |
| **Faixa Osc 3** | 0,02 Hz (spec), 0,025 Hz (Putney/Giordani), 0,015 Hz (tabela), 0,043 Hz no dial 1 | Segue a tabela, dial 0 = período >20 s (fábrica). |
| **Saída de controle** | 15 V (serviço p.6) × 5 V (serviço p.7, Handbook) | ±5 V (erro de digitação em p.6). |
| **Mola** | 25/30 ms (Handbook/Putney) × "59 ms" (iVCS3, base) | 25/30 ms como base; 59 ms vira parâmetro de ouvido. |
| **Colunas A/B/C** | Layout 1 (Putney) vs Layout 2 (Synthi, Mk2 deduzido) | Layout 2 padrão, Layout 1 em modo "Mk1". |

---

## 4. Lacunas

1. Papers do filtro e do anel: PDFs a serem baixados por você (ver §0). Também: **os componentes do filtro do paper (R9 = 56 kΩ, R13 0–500 kΩ) não batem em designador com o esquema do manual (R93X, R93, R95, R100…)**: preciso reconciliar lendo o artigo. [NÃO REVERIFICADO]
2. Matriz do VCS3 Mk2 em foto (layout deduzido).
3. Curvas de potenciômetro: o iVCS3 mediu 11 pontos mas não publicou a tabela, exceto o Decay. Para o resto, partimos do esquema (a maioria é linear/log de 5K e 10K). Os knobs "log" têm taper desconhecido [SUPOSIÇÃO: audio taper padrão].
4. Impulso e espectro da mola real; espectro do ruído e curva do Colour.
5. Forma exata do seno de Osc 1 (formador de diodos): vamos resolver o circuito (etapa 3) em vez de adivinhar; comparar com os ciclos do LeSyntheV5.
6. Valor do pino verde; valor do 5º polo pós-74; slew do filtro.
7. KS: lógica TTL componente a componente.
8. Áudio do hardware real (`docs/fontes/audio/`): nada ainda.

---

## 5. Perguntas (todas respondidas em 2026-12-13; ver "Decisões registradas" em `plano.md`)

1. **Portamento do KS.** Nenhum documento da EMS descreve portamento; só aparece como placa extra em um clone. Proponho **não incluir na v1** (fidelidade), e talvez uma opção "extras" depois. Ok?
2. **Rejeição do anel.** Proponho modelar o vazamento em volts (típico 5 mVpp, máx. 10 mVpp com 1,5 Vpp de entrada) em vez de "−60 dB". Ok?
3. **Níveis das ondas.** Proponho usar os valores de fábrica (Osc 1: 1,5 Vpp; Osc 2: pulso 2 Vpp, rampa 3,5 V; Osc 3: 6 Vpp) e guardar os outros como nota. Ok?
4. **Trapézio.** De onde veio "−3 a +4 V" no Synthi? Se não houver fonte, proponho ±3 V nos dois (senão o mesmo patch soaria diferente nos dois plugins, e você pediu que soasse igual).
5. **Papers.** Pode baixar no navegador e salvar em `docs/fontes/`: Civolani e Fontana (DAFx-08), Zambon e Fontana (DAFx-11), Hoffmann-Burchardi (DAFx-09)? Preciso deles antes da etapa 4, não antes da 1.
6. **Entradas do plugin e Ableton.** Instrumentos no Live normalmente não recebem áudio de entrada. Vou testar na etapa 1 (ver plano, risco R1). Se não funcionar, a alternativa é um plugin "efeito" que recebe MIDI por outro caminho (complicado) ou entrada por sidechain apenas. Quer que eu priorize MIDI+instrumento (e deixe a entrada externa como "se o Live deixar")?
