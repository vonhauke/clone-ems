# Plano — Monza VCS3 / Monza AKS

Status: **aprovado pelo Pedro (2026-12-13). Etapa 1 em andamento.**

**Decisões registradas (respostas às perguntas de `pesquisa.md` §5):**
1. Portamento do KS: fora da v1 (talvez uma opção "extras" depois).
2. Vazamento do anel modelado em volts (típico 5 mVpp, máx. 10 mVpp com 1,5 Vpp de entrada).
3. Níveis das ondas: valores de fábrica do `EMS SM.pdf` (Osc 1 1,5 Vpp; Osc 2 pulso 2 Vpp, rampa 3,5 V; Osc 3 6 Vpp); os outros ficam como nota.
4. Trapézio: ±3 V nos dois plugins.
5. Artigos: Pedro colocou PDFs em `docs/fontes/` (conferir antes da etapa 4).
6. Plugin é **instrumento** (MIDI sempre funciona) e tenta receber áudio por sidechain; se o Live não permitir, só as entradas externas ficam indisponíveis (versão "efeito" fica para depois).

> Nota de processo: esta pesquisa e este plano foram feitos com o Sonnet 5.5. Você pediu Opus para esta fase. Recomendo que você releia com atenção as seções 3.3 (matriz), 3.6 (filtro) e 3.7 (anel); se quiser, refazemos só essas no Opus antes de aprovar.

## 1. Arquitetura

```
clone-ems/
  engine/            C++17, SEM JUCE. Biblioteca estática "monza_engine".
    include/monza/   um cabeçalho por módulo (Matrix, Osc, Noise, Filter, RingMod, Envelope, Spring, OutputChannel, InputAmp, Joystick, Meter, KS, Tolerance)
    src/
    tests/           Catch2 (baixado pelo CMake). Medidores e alvos de fábrica.
  tools/
    render/          linha de comando: patch (JSON) → WAV (renderiza fora da DAW)
    solve/           scripts Python: resolvem curvas dos circuitos (offline) e geram tabelas
    medicoes/        roda os testes e gera docs/medicoes.md
  plugin/            JUCE 8 (baixado pelo CMake): processador, parâmetros, estado, MIDI
  ui/                painéis em vetor (SVG → Drawable), matriz, KS
  assets/            patches (JSON) e presets
  docs/              pesquisa.md, plano.md, medicoes.md, pendencias.md, fontes/ (fora do Git)
  .github/workflows/ build.yml (Windows + macOS arm64), testes, pluginval
```

- **Um motor, dois plugins.** CMake cria dois alvos (`MonzaVCS3`, `MonzaAKS`) com os mesmos fontes do motor; só mudam a interface, o nome, o código do plugin e o layout inicial da matriz. Formatos: VST3 e Standalone. macOS: arm64.
- **Estado do plugin** = todos os knobs (parâmetros automatizáveis, 0–10 como no painel), joystick (2 parâmetros), matriz (16×16, com tipo de pino por célula, salva como dado extra no estado), sequência do KS (256×6 bits), semente da tolerância e opções. A matriz e a sequência **não** são parâmetros de automação (são "estado de valor"); restaurar o projeto devolve tudo igual.
- **Interno em volts.** Tudo é `float` em volts, trilhos +12 / −9 V; `double` só nos solucionadores (matriz, ferramentas offline).
- **Mapa da matriz é dado, não código:** uma tabela `rows[16]` e `cols[16]` (quem ocupa cada uma), com dois conjuntos: *Layout 2* (Synthi/Mk2, padrão) e *Layout 1* (Mk1). Trocar um mapa = editar um arquivo.

## 2. Taxa de amostragem e orçamento de CPU

- Osciladores, ruído, filtro, anel, envelope, canais e matriz rodam a **4× a taxa do host** (192 kHz a 48 kHz). Mola e KS rodam à taxa do host / taxa de controle. Um único filtro de decimação (meia-banda em cascata) no fim; a latência fica documentada. Filtro e anel podem pedir 8× (decidido pela medição).
- **Matriz:** é uma rede linear. Resolvemos a rede de resistores (linhas com impedância de saída, pinos, entradas de 10 kΩ) **só quando um pino ou um knob de nível muda**, produzindo uma matriz 16×16 de ganhos efetivos; por amostra é só multiplicar. Mudanças são suavizadas (5–10 ms). Orçamento: <1 % de um núcleo.
- **Realimentação** pelas linhas 1–2 (saída dos canais → matriz → canais): um atraso de 1 amostra na taxa sobreamostrada. Aproximação documentada; medir se afeta a auto-oscilação.
- Orçamento alvo (M4 Max, 48 kHz, buffer 256): **<10 % de um núcleo** por instância com o patch pesado (3 osc + filtro + anel + envelope + mola). Cada etapa mede e registra em `docs/medicoes.md` ("CPU").

## 3. Método por bloco

Em todos: (a) pegar o circuito do esquema; (b) escrever o modelo; (c) comparar com os alvos de fábrica; (d) imperfeições como parâmetros dependentes de uma semente única de "tolerância".

### 3.1 Tolerância de componentes (um knob global, 0–100 %)
Sorteia, a partir de uma semente salva no estado, desvios dos componentes que variam de unidade para unidade: tracking Osc 1×2, par casado, assimetria das formas, R148/Vp de Q45 (tempos do envelope), Vp dos JFETs, tolerâncias dos pinos (5 %, 2 %), colour do ruído, vazamentos do anel e dos VCAs. 0 % = nominal. Mais um controle separado de **deriva térmica** (0,33 %/°C na escala do exponencial, lento).

### 3.2 Alimentação
Constantes +12/−9 V; ceifa suave nos trilhos em cada estágio (função por estágio, não um limitador global).

### 3.3 Matriz (Opus)
Nós: 16 linhas (fonte de Thévenin: tensão do módulo + impedância de saída, 300 Ω–3 kΩ conforme o nível) e 16 colunas (10 kΩ ao terra). Pino = resistor (2k7, com a tolerância do tipo). Pinos verdes: valor a decidir (suposição; vira parâmetro). Solução por análise nodal, 32 nós, Cholesky/LU em `double`. A entrada de cada módulo usa a tensão do nó da coluna. Sensibilidades (0,32; 0,26; 0,2; 0,4 V/oit) vêm do circuito do módulo e são conferidas contra o manual (que as define com um pino de 2k7). Inclui o modo opcional "matriz com buffer" (pinos que não carregam as linhas) e o modo "diafonia" (adiado).

### 3.4 Osciladores 1, 2 e 3 (Sonnet)
- Estado: integrador + chave histerética (fase) com exponencial `f = f0·2^(V/escala)`; `f0` e o dial vêm de uma calibração por tabela (dial → volts linear: 1,5 oit./divisão).
- Formas: geradas na taxa sobreamostrada com correção de bordas (PolyBLEP/BLAMP) e depois passadas por **curvas estáticas resolvidas do circuito** (formador seno do Osc 1 com diodos e Shape; deslocador DC e retificador do Osc 2/3 para triângulo/rampa/pulso, assimétricos). As curvas saem de `tools/solve` (varredura DC do circuito em Python/SciPy) e viram tabelas no código.
- Osc 3 exponencial com tolerância pior; vazamento Osc 3 → Osc 2/1 opcional ("vintage", dependente do Shape).
- Testes: dial 6 = 261 Hz; dial 8 = 2088 Hz (±1 divisão); dial 10 ≥ 10 kHz; níveis; rastreio 261 Hz–2 kHz com ≤3 batimentos/s; Osc 3: 63 Hz/500 Hz/período >20 s.

### 3.5 Ruído (Sonnet)
Fonte: ruído branco gaussiano de alta qualidade (PRNG fixo, com semente) com cauda não gaussiana opcional (diodo "áspero"); rede de colour (filtro de inclinação passivo derivado do esquema); nível ≈3 Vpp com Colour 5. **Medido contra o ruído real: não há medição.** Fica para a escuta.

### 3.6 Filtro (Opus)
- Dois modelos:
  1. **Referência offline** (double, taxa alta, solucionador exato): modelo não linear de escada de diodos no estilo Civolani/Fontana, com os valores do nosso esquema. Serve de "verdade" para os testes. Depende de ler os papers.
  2. **Tempo real:** o modelo polinomial (Zambon/Fontana) ou o de 3 estados (GriffinBoy, sem revisão por pares); decidir após ler e medir o erro contra a referência. Sobreamostrado 4×–8×.
- Response: JFET Q26 como resistor controlado → ganho de realimentação em função de Response e da frequência do FET (Vp tolerância). Auto-oscila só acima de 5; ≈1,5 Vpp; 261 Hz no 5.
- Opção pós-1974 (5º polo) e opção "slew" do CV (passa-baixa de 1ª ordem; constante de tempo a derivar do esquema).
- Testes: auto-oscilação (limiar, amplitude, THD), frequência no 5, faixa ~10 Hz–12 kHz, ruído <5 mV, resposta em frequência contra a referência.

### 3.7 Modulador em anel (Opus)
Célula de Gilbert: `I ∝ tanh(v1/2Vt)·tanh(v2/2Vt)` com assimetrias (Hoffmann-Burchardi), buffers de entrada com acoplamento AC (C41–C44) e saída com R/C do esquema. Vazamento da entrada A (deriva) e B (estável) como parâmetros; **vazamento em volts** (típico 5 mVpp com 1,5 Vpp, se você aprovar). Testes: entradas iguais → 2f; rejeição conforme a pergunta nº 2. Depende de ler o paper.

### 3.8 Envelope / trapézio (Sonnet, com Opus se o repique falhar)
Equações do circuito em tempo contínuo discretizadas por integração implícita: estado do integrador grampeado (rampas de attack/decay, exponencial no decay 0,4 V/oit), RC de On/Off (C48, R143, R148, Vp de Q45), chave histerética, re-disparo contínuo (Giordani figs. 10–12). VCA: Q48 como resistor controlado por tensão (`Rds = R0/(1−Vgs/Vp)` na região de triodo) + vazamento ajustado por PR7/PR13. Testes: todos os valores de fábrica da parte 3 do seu prompt.

### 3.9 Reverb de mola (Sonnet)
Duas molas em paralelo (25 e 30 ms), cada uma: cadeia de allpass de 1ª ordem (dispersão, no estilo Parker/Välimäki) com chirps nas duas bandas, mais ganho de realimentação; excitação com ceifa; captador com resposta que varia 10:1; Mix por JFET (curva do Q10) + CV (−2…+2 V). Parâmetros de escuta expostos no ajuste interno (comprimento, dispersão, brilho). Testes: seco com Mix 0; crescente de 2; ceifamento simétrico.

### 3.10 Canais de saída, entradas, joystick, medidor (Sonnet)
- Saída: filtro de tom de um knob (corte de graves ↔ agudos, plano no centro), JFET Q14/Q18 como atenuador + somador de CV (15 dB/V), pan, ceifa do amplificador. Saídas de controle sem pan para PB1/PB2.
- Entrada: ganho ×2,1 (linha) e ×213 (microfone), ceifa nos trilhos; recebem o áudio do host (ver risco R1).
- Joystick: 2 eixos, ±2 V (parâmetro), Range por eixo.
- Medidor: ponteiro com balística; modos Sinal/Controle.

### 3.11 KS (Sonnet; Opus só se a lógica do sequenciador der problemas)
- **Teclado:** 30 teclas, código de 5 bits → DAC → volts por `Pitch Spread`; dinâmica (inverte trapézio) e gatilho; sai por Input 1/2 como no Handbook (linhas 8 e 9) e Jones socket.
- **Sequenciador:** memória circular de 256 posições × 6 bits, relógio de "Sequence Length", modo skip em alta velocidade, RECORD (espera a primeira nota), PLAY (fecha o loop, reinicia), RANDOM, transposição (+7, +4, +2, +1), chave REALTIME/SEQUENCER, medidor mostra a posição. Saída de pitch na linha 16.
- **MIDI:** notas mapeadas a 30 teclas (nota base configurável); velocity → dinâmica; sincronismo com o tempo do host opcional (256 posições = N batidas); relógio livre é o padrão.
- Teclado tocável com o mouse na interface.

## 4. Testes

- **Unitários e "alvos de fábrica"** (Catch2): um teste por linha da tabela da parte 3 do seu prompt, com a tolerância da EMS. Medidores próprios: contador de frequência (FFT com interpolação), Vpp, THD, contagem de batimentos, rejeição, tempos (On, Decay, repique).
- **Relatório:** uma ferramenta roda os testes e escreve `docs/medicoes.md` (alvo × medido × diferença × passou?). Nada é escrito à mão.
- **Regressão:** WAVs de referência por preset, comparados por espectro com tolerância.
- **Plugin:** pluginval (rigor 5) no VST3, ida e volta do estado (matriz, parâmetros, sequência), automação de parâmetros, estalos (teste de descontinuidade) no render fora da DAW.
- **CI (GitHub Actions):** Windows e macOS arm64; compila os dois plugins; roda testes; guarda os VST3 como artefatos. macOS: assinatura "ad hoc" (`codesign -s -`); você remove a quarentena com `xattr -dr com.apple.quarantine` (como no Breu1176).
- **Comparação de escuta:** ciclos do LeSyntheV5 (só para comparar) em gráfico e espectro; patches clássicos; gravações do hardware, se você conseguir.

## 5. Etapas

Cada etapa termina com: build verde, testes passando, resumo em linguagem simples e "o que ouvir". Recomendação de modelo no início de cada etapa.

| # | Etapa | Modelo | Por quê | Entrega verificável |
|---|---|---|---|---|
| 1 | Esqueleto JUCE + CMake, dois alvos, CI Win + macOS, plugin silencioso com entrada de áudio, sidechain e MIDI | Sonnet | infraestrutura | Carrega no Ableton (Mac); **teste do risco R1** (entrada de áudio num instrumento) |
| 2 | Matriz, canais de saída, medidor, entradas e joystick, sem interface (parâmetros) | **Opus** | matriz = coração do modelo | rede resistiva testada contra contas à mão; vazamento e mútua carga |
| 3 | Osciladores 1–3 e ruído + calibração do dial | Sonnet | método definido | alvos de Osc 1/2/3 e ruído; primeira escuta |
| 4 | Filtro e anel | **Opus** | não linearidades e equações de artigos | alvos do filtro e do anel; gráficos contra a referência |
| 5 | Envelope e reverb | Sonnet (Opus se o repique falhar) | circuito dado | alvos do envelope e do reverb |
| 6 | Entradas externas, joystick, CV, MIDI | Sonnet | integração | patches com áudio externo e MIDI |
| 7 | KS | Sonnet | lógica digital | gravar/tocar/parar, 256 posições, sincronismo |
| 8 | Interface: painéis VCS3 e AKS, matriz clicável, tampa do KS | Sonnet | desenho em vetor | painéis, salvar/restaurar tudo |
| 9 | Presets, ajuste fino de escuta, otimização de CPU | Sonnet | iteração | presets reconhecíveis; CPU documentada |

Se um teste falhar três vezes seguidas sem causa, paro e sugiro trocar para o Opus.

## 6. Riscos

- **R1 — Áudio de entrada em instrumento no Ableton. RESOLVIDO (2026-12-13, teste do Pedro no Live/Mac):** os dois plugins carregam como instrumentos com MIDI e o Live mostra o seletor **Sidechain** (escolha de pista, Post FX, Gain, Mix). As entradas externas usarão esse caminho. Falta só conferir que o áudio chega de fato quando houver som (etapa 6).
- **R2 — Layout da matriz Mk2** deduzido; o mapa fica trocável.
- **R3 — Filtro:** os artigos não foram lidos; o modelo de 3 estados não foi revisado por pares. Mitigação: referência offline.
- **R4 — Mola sem medição.**
- **R5 — Esquemas parcialmente não reconferidos** (Osc 3, ruído, envelope, anel, entradas): eu confiro cada imagem no começo da etapa do bloco.
- **R6 — Nomes.** "Monza VCS3" e "Monza AKS" contêm os nomes dos produtos da EMS (que ainda existe). É decisão sua; o risco é de marca, não técnico.
- **R7 — Direitos de imagem:** fotos são só referência; painel redesenhado.
- **R8 — macOS sem Developer ID:** instalação exige remover quarentena.

## 7. O que preciso de você antes de começar

Responder as 6 perguntas de `docs/pesquisa.md` §5 (as nº 1, 2, 4 e 6 mudam o desenho) e baixar os 3 artigos (nº 5, necessário só antes da etapa 4). Confirmar que o repositório `vonhauke/clone-ems` existe e que posso criar `.github/workflows` nele (não há Git inicializado em `C:\Users\pedro\clone-ems`).
