# Pesquisa – EMS VCS3 e Synthi AKS

Dec 12, 2026 · @Pedro Monteiro de Souza

Dossiê de fontes para o plugin que vai clonar o VCS3 e o Synthi AKS. Segue a lógica da pesquisa do 1176: separar o que é **fato documentado** (com fonte) do que é **inferência**, apontar onde as fontes discordam e listar o que ainda falta obter. Fecha com o que isso significa para o prompt.

---

## 1. Resumo em 10 linhas

1. **VCS3 e Synthi A/AKS são o mesmo circuito.** O Synthi A é o VCS3 numa maleta; o AKS é o Synthi A com teclado capacitivo e sequenciador digital (KS) na tampa. Um único motor de som serve aos dois plugins; muda o painel, a orientação da matriz e o KS.
2. **Os esquemas originais não são de domínio público.** A EMS ainda existe (Robin Wood, Cornualha) e detém os direitos. Há cópias circulando (Yusynth, arquivo Andrews, vendedores), mas com qualidade e completude variáveis.
3. **A melhor fonte técnica aberta é o guia de Graham Hinton** (modificações e serviço), com referências de componentes, procedimento de calibração em 49 passos e defeitos conhecidos do projeto.
4. **A especificação oficial mais completa é o *Synthi Educational Handbook* (Peter Grogono, 1972)**, com faixas, níveis, tensões de controle e mapa da matriz de cada módulo.
5. **O filtro é o componente mais estudado academicamente:** três artigos de Fontana e colegas (2008, 2010, 2011) e um paper recente (2026) de modelo reduzido. Há equações prontas.
6. **O filtro mudou em 1974:** antes, 18 dB/oit ("4 polos que soam como 3"); depois, 24 dB/oit (capacitor extra). Precisamos decidir qual clonar, ou oferecer os dois.
7. **A escala de afinação não é 1 V/oit:** 0,32 V/oit nos osciladores 1 e 2, 0,26 no oscilador 3, 0,20 no filtro. Isso afeta como o plugin mapeia MIDI.
8. **A matriz não tem buffer:** cada pino é um resistor de 2k7 e a soma é uma média ponderada, então pinos novos alteram ligações existentes. Isso faz parte do caráter e é raramente emulado.
9. **Existem emulações comerciais para usar como referência de escuta** (Arturia Synthi V, XILS 3, iVCS3 oficial) e clones de hardware licenciados por módulo (Analogue Systems RS-500e e RS-510e).
10. **Lacunas principais:** medições publicadas do hardware real (resposta do filtro medida, formas de onda, espectro do ruído, resposta ao impulso da mola) são raras; quase tudo é comparação com SPICE ou escuta.

---

## 2. Fontes primárias (fabricante e época)

| Documento | O que tem | Onde | Observação |
| --- | --- | --- | --- |
| **VCS3 "The Putney" User Manual** (EMS) | Manual de operação original, 49 págs. | ManualsLib (EMS VCS3 Putney); cópia citada no fórum VCV como dl.lojinx.com/analoghell/EMSVCS3-UserManual.pdf | Fonte usada por quase todas as emulações |
| **The Synthi Educational Handbook** (P. Grogono, abr. 1972, EMS of America) | Manual do Synthi AKS: especificação de cada módulo, mapa da matriz, teclado e sequenciador, "Prestopatches", manutenção | vasulka.org/archive/…/SynthiEducHandbook.pdf (PDF completo, OCR parcial) | **Fonte nº 1 de ficha técnica.** Ver seção 5 |
| **Folheto do VCS3, 1969** | Texto de lançamento; diz que quase todos os controles seguem lei logarítmica | theatrecrafts.com/archive/documents/ems\_vcs3\_brochure1969.pdf | Útil para curvas dos potenciômetros |
| **AKS Service Manual** | Manual de serviço do AKS | Circula em anúncios de venda (Reverb) e vendedores de esquemas; não achei cópia aberta confiável | **Obtido: está na pasta EMS e foi transcrito (ver seção 14**) |
| **Site oficial EMS (Cornwall)** | Ainda fabrica Synthi A e VCS3; vende peças e serviço; aponta para o guia Hinton | emssynthesisers.co.uk (e emsstory.html, histórico e equipe) | Contato para consulta técnica e de direitos |
| **Manuais dos teclados DK1/DK2 e do KS** | Teclado dinâmico (DK1), duofônico (DK2), KS (teclado sequenciador) | Páginas de produto arquivadas da EMS (Wayback); trechos no Handbook | KS: Hinton tem esquema redesenhado |

---

## 3. Esquemas e documentação de serviço

**Status legal:** os esquemas da EMS não são públicos. Yves Usson (Yusynth) disse isso ao publicar seu filtro e tentou contatar Robin Wood sobre direitos. Erica Synths e Analogue Systems tratam o tema com cuidado: a primeira não copiou nada, a segunda é licenciada.

| Fonte | Conteúdo | Confiabilidade |
| --- | --- | --- |
| **Página X-VCS3 do Yusynth** (yusynth.net) | Segundo o fórum electro-music, ele publicou ali o manual de serviço original | Alta, se ainda estiver no ar; verificar |
| **Arquivo DIY da Andrews University** – physicsenterprises.andrews.edu/diy\_archive/schematics/synths/vcs3.zip | Parte dos esquemas (envelope, oscilador, fonte) | Parcial |
| **phutney.com** | Placas clone "Phutney" e esquemas associados | Clone fiel; usar como cruzamento |
| **Synthfool** | Parte dos esquemas | Parcial |
| **soundofmusic.se/vintageshop** | Vendia esquemas eletrônicos | Comercial, qualidade desconhecida |
| **Hinton – guia de modificações** (seção 4) | Referências de componentes (R176, R209, R244, PR1–PR21, Q59/Q60…) e esquema redesenhado do KS | Alta; autor é técnico de referência indicado pela própria EMS |
| **Civolani & Fontana 2008** | Esquema do VCF redesenhado no artigo (Fig. 1), com Q1–Q4, U1, R9, R13, diodos 1N4148 | Alta para o filtro |
| **Arquivo emsvcf1.txt** (fórum Yusynth) | Netlist do filtro EMS importável em simulador | Útil para SPICE; verificar contra esquema |

**Organização física (Hinton):** três placas, da esquerda para a direita:

- **Placa A:** regulador da fonte, amplificadores de saída e reverb. No VCS3 MkII e no AKS ela foi trocada por uma fonte mais robusta e outros amplificadores de saída.
- **Placa B:** modulador em anel, filtro, envelope (shaper) e amplificadores de entrada.
- **Placa C:** osciladores, ruído e medidor. Houve várias versões com pequenas diferenças.

---

## 4. Manutenção, calibração e defeitos conhecidos (guia Hinton)

Fonte: hinton-instruments.co.uk/ems/ com as páginas emsmods (introdução), essential, recommended, optional, emsmisc e emshof. Os pontos que interessam para a modelagem:

**Calibração rápida (o "estado de fábrica" a reproduzir):**

- Fonte: +12 V (PR2) e −9 V (PR1)
- Oscilador 1: 261 Hz com o dial em 6 (PR15); 2088 Hz com o dial em 8
- Oscilador 2: 261 Hz (PR19); 2088 Hz
- Oscilador 3: 63 Hz com o dial em 8 (PR21)
- Filtro: 261 Hz com Frequency em 5 (PR6)
- Envelope: trapézio a 65 Hz no repique (PR12); "on" máximo ≥ 4 s; decay máximo ≥ 15 s; recicla com Off em 5, mas não acima de 7
- Ruído: cerca de 3 V pico a pico
- Modulador em anel: rejeição da fundamental e do 1º harmônico (PR8–PR11)
- Reverb: mixagem acima de 2 no knob Mix (PR3)

> Esses pontos dão ao plugin uma **calibração de referência verificável**: dial 6 do osc 1 = 261 Hz, dial 8 = 2088 Hz (3 oitavas em 2 divisões).

**Defeitos e características do projeto original (fazem parte do som):**

- **Deriva térmica do conversor exponencial:** pares de transistores colados com epóxi, que não acompanham a temperatura. Coeficiente do transistor ≈ −0,3354 %/°C. Por isso o VCS3 desafina e é difícil de tocar melodicamente.
- **Resistores de soma diferentes** para o knob do painel e o trimpot interno, com coeficientes térmicos diferentes.
- **Potenciômetros "slow-motion"** usam só 180° de 270°.
- **Matriz sem buffer:** a saída às vezes vem direto do cursor de um potenciômetro de nível, então colocar pinos ou mexer em níveis perturba outras ligações. A soma é uma média ponderada, não uma soma verdadeira, e os intervalos musicais não se somam corretamente.
- **Inversão de sinal na matriz**, com duas inversões que se cancelam. A matriz do Synthi A é girada 90° em relação à do VCS3, com ponta e corpo do pino invertidos.
- **Trapézio de polaridade invertida:** fica negativo quando ligado e positivo quando desligado.
- **Tecla de disparo especificada em +4 V**, com um FET selecionado que não existe mais.
- **Amplificador de entrada:** ganho máximo com atenuação depois, o que o torna um mau pré de microfone. Ganho ×2 ou ×200.
- **Oscilador 3 sem o trimpot de 100 Ω de ajuste da lei exponencial;** os osciladores 1 e 2 têm.
- **KS:** TTL 7400 e memórias MOS de registrador de deslocamento obsoletas e sensíveis a estática. Os sensores de toque dependem de um comportamento não documentado da entrada TTL.

**Modificações clássicas (candidatas a opções no plugin):** sync de osciladores, matriz com buffer, entrada 1 V/oit, polaridade do trapézio, osc 3 com faixa comutável, PWM/shape por tensão, filtro 18/24 dB e "slew" do CV do filtro. O iVCS3 vende essas mods como compra no app.

**Pinos da matriz (valores medidos e documentados):**

- Branco: 2k7, 5 % (medidos entre \~2565 e 2835 Ω); o mais comum
- Vermelho: 2k7, 2 %; para afinação precisa, como CV de pitch
- Verde: resistência maior, atenua; para modulação sutil. O iVCS3 trata o verde como ganho 0,66 (a confirmar)
- Pinos do Synthi 100 são de 10k e não devem ser misturados

---

## 5. Ficha técnica consolidada

Fonte principal: Synthi Educational Handbook (1972). Divergências na coluna da direita.

| Módulo | Especificação (Handbook 1972) | Matriz | Outras fontes / divergências |
| --- | --- | --- | --- |
| **Oscilador 1** | Senoide + rampa; 1 Hz–10 kHz no dial; 2 Vpp cada; 0,32 V/oit | linha 3, coluna I | SOS: o shape da senoide é uma retificação; abaixo de 1 Hz até \~10 kHz. iVCS3: senoide 1,5 V de pico, dente de serra 2 V de pico |
| **Oscilador 2** | Quadrada + triângulo (+ rampa); 1 Hz–10 kHz; quadrada 2 Vpp, rampa 3 Vpp; 0,32 V/oit | linha 4, coluna J | Shape: pulso 0–100 %; triângulo vira dente de serra e rampa |
| **Oscilador 3 (LFO)** | 0,02–500 Hz; quadrada 4 Vpp, triângulo 3 Vpp, rampa 6 Vpp; **0,26 V/oit** | linhas 5 e 6, coluna K | SOS: 0,025 Hz (40 s por ciclo). VCV: mínimo medido \~0,04 Hz (23,7 s) |
| **Ruído** | Branco e colorido; 3 Vpp | linha 7 | SOS: colour vai de grave (vermelho) a agudo (azul). XILS e SOS: ruído original mais áspero que as emulações |
| **Filtro/oscilador** | 5 Hz–10 kHz; até 18 dB/oit; Q até 20; **0,2 V/oit** | linha 10, colunas H e N | SOS: \~12 dB/oit na 1ª oitava e \~18 dB/oit depois; ressonância derruba os graves (EMS o chamava de passa-baixa/passa-banda). RS-500e: 20 Hz–20 kHz; CV fixo só acompanha bem \~2 oitavas |
| **Modulador em anel** | Entrada máx. 1,5 Vpp; saída máx. 6 Vpp; rejeição \~−50 dB com 1,5 V | linha 13, colunas E e F | Só controle de nível de saída. iVCS3 modela como célula de Gilbert com assimetrias |
| **Envelope (trapézio)** | Attack 2 ms–\~1 s; On 0–2,5 s; Decay 3 ms–15 s; Off 10 ms–5 s + posição "inibe repique"; sinal 5 Vpp máx.; controle ±3 V DC; decay 0,4 V/oit | linhas 11 e 12, colunas D e L | **SOS mediu On \~5 s e Decay \~60 s** na unidade dele. Repique até \~60 Hz (pode virar LFO ou oscilador grave). Hinton: decay ≥ 15 s |
| **Reverb de mola** | Duas molas; atrasos de 25 ms e 30 ms; 5 Vpp máx.; controle −2 V (0 % mix) a +2 V (100 %) | linha 14, colunas G e M | Reverb **controlado por tensão** (mix). SOS: decaimento máx. \~2 s e microfonia com os alto-falantes internos. iVCS3: repetição de pulso de 59 ms |
| **Joystick** | Duas saídas de ±1,5 V DC | linhas 15 e 16 | SOS: \~±2 V; faixa X/Y ajustável; curso quadrado |
| **Medidor** | ±1 V DC (controle); 4 Vpp (sinal) | — | Saída de osciloscópio no painel traseiro |
| **Amplificadores de entrada** | 2,5 V AC (sinal); ±2,5 V DC (controle); 5 mV AC (mic) | linhas 8 e 9 | Hinton: ganho ×2 ou ×200 |
| **Amplificadores de saída** | 2 Vpp em 600 Ω (com pan); 10 Vpp em 50 Ω (sem pan); ±5 V DC em 10 kΩ (saídas de controle) | linhas 1 e 2; colunas A, C, O, P | Cada canal: nível, pan e filtro de saída (corta graves ou agudos, ou plano). VCS3 tem 2 amplificadores e 2 alto-falantes internos |
| **Teclado (AKS)** | 30 contatos de toque; pitch + dinâmica; \~2½ oitavas | linhas 8, 9 e 16 | Teclado capacitivo azul na tampa |
| **Sequenciador (KS)** | 256 eventos; clock por controle lido no medidor; uma sequência de 25 s pode variar de 2 s a 4 min | — | Hinton: TTL + memória MOS |
| **Matriz** | 16×16 pinos; colunas A–P, linhas 1–16 | — | Linhas = fontes; colunas = destinos |
| **Fonte** | 200–250 V ou 100–130 V AC, 50–60 Hz | — | Trilhos internos +12 V / −9 V (Hinton) |

**Níveis de sinal (SOS):** não seguem o padrão de 10 Vpp. Osciladores: 3, 4 ou 6 V conforme a onda; filtro 5 V; ruído 3 V. O VCV mediu cerca de 3 Vpp para senoide e triângulo e 6 Vpp para rampa.

**Escalas de CV (SOS):** osc 1 e 2 = 0,32 V/oit; osc 3 = 0,26 V/oit; filtro auto-oscilando = 0,20 V/oit. Fontes externas precisam do dobro (0,64; 0,52; 0,40) porque entram por amplificadores de CV. No DK1, a afinação 1:1 fica entre 6 e 7 no knob de entrada e deriva com o aquecimento.

---

## 6. Versões e diferenças (o que decidir antes de clonar)

| Versão | Ano | Diferenças relevantes |
| --- | --- | --- |
| **VCS1** ("Don Banks Music Box") | 1968 | Protótipo: 2 osciladores, 1 filtro, 1 envelope. Ver Gardner (2017) |
| **VCS3 Mk1 "The Putney"** | 1969 | Fonte da Mk1 diferente; vendedores dizem que soa diferente das posteriores |
| **Synthi A ("Portabella")** | 1971 | Mesmo circuito, em maleta de Spartanite; matriz girada 90° |
| **Synthi AKS** | 1972 | Synthi A + KS (teclado de toque + sequenciador de 256 eventos). Fonte mais robusta e outros amplificadores de saída |
| **Synthi VCS3 MkII** | \~1972 em diante | Placa A nova (fonte e amplificadores de saída); "esquema um pouco alterado" (sequencer.de) |
| **Filtro pós-1974** | início de 1974 | Capacitor extra na base da escada de diodos → 24 dB/oit ("5 polos"). Muitos músicos preferem o pré-74 |
| **EMS Cornwall (atual)** | 1995→ | Fabricação nas especificações originais ou modificadas; dono de uma de 2017 diz não ouvir diferença para uma Mk2 vintage |

**Detalhe do filtro (AMSynths e Stinchcombe):** a EMS descrevia em 1970 o filtro como passa-baixa com 12 dB na primeira oitava e 18 dB/oit depois, comportamento de passa-banda em ressonância média e Q máximo de 20. Eletronicamente são 4 polos, mas a escada de diodos soa como 18 dB; a versão "24 dB" na verdade tem 5 polos.

**Slew do CV do filtro:** o original tem um capacitor que suaviza o CV do filtro, e daí vem o "borbulhar" característico. A mod "rápida" remove o capacitor. O RS-500e tem chave para os dois modos.

---

## 7. Pesquisa acadêmica sobre modelagem

### Filtro (o módulo mais documentado)

| Trabalho | Contribuição | Acesso |
| --- | --- | --- |
| **Civolani & Fontana – "A nonlinear digital model of the EMS VCS3 voltage-controlled filter", DAFx-08** | Circuito com diodos 1N4148 (η = 1,836), par diferencial Q1/Q2, Q4 (BC109C) gera a corrente de controle, realimentação por op-amp U1 com R13 de 0–500 kΩ contra R9 = 56 kΩ (ganho de 0 a \~10). Sistema não linear de 4 estados, RK4 a 88,2 kHz, iteração de ponto fixo. Validado **contra PSpice**, não contra hardware | core.ac.uk/download/53333938.pdf (aberto) |
| **Fontana & Civolani – "Modeling of the EMS VCS3 VCF as a Nonlinear Filter Network", IEEE TASLP 18(4), 2010** | Reformula como rede de filtros com laços sem atraso resolvidos por ponto fixo; 176,4 kHz | IEEE (pago); ver unpaywall |
| **Zambon & Fontana – "Efficient Polynomial Implementation of the EMS VCS3 Filter Model", DAFx-11** | Forma polinomial que evita funções transcendentais; mais rápida e mais precisa | dafx.de (aberto) |
| **Fontana & Bozzo – laços sem atraso (2018, 2019)** | Métodos de ponto fixo explícito e Newton-Raphson | Citados no paper de 2026 |
| **"An Efficient Three-State Model of the EMS VCS3 VCF" – GriffinBoy, jul. 2026** (fórum HISE) | Reduz o modelo de 4 para 3 estados; midpoint não iterativo; 2× de oversampling instável, 4× estável, 8× preferido; \~4× mais barato; vídeo de comparação de áudio | forum.hise.audio/topic/14907 (PDF aberto). Paper interno, sem revisão por pares |
| **Tim Stinchcombe – análise de filtros de escada de diodos** | Análise matemática detalhada, compara Moog, TB-303 e EMS; explica "4 polos = 18 dB" | timstinchcombe.co.uk |
| **Thread KVR "Diode ladder filter"** | Discussão de modelagem com acoplamento entre estágios | kvraudio.com/forum (p=4878962) |

### Modulador em anel, reverb, osciladores e o sistema completo

| Trabalho | Uso |
| --- | --- |
| **Hoffmann-Burchardi, DAFx-09 – "Asymmetries make the difference"** | Modulador em anel **a transistor** com assimetrias; base do modelo do iVCS3 (o VCS3 usa transistores, não anel de diodos – a confirmar no esquema) |
| Hoffmann-Burchardi, DAFx-08; Parker, DAFx-11; Bernardini et al., AES 2018 (WDF) | Anéis de diodos; úteis se o esquema mostrar diodos |
| **Giordani & Petrolati – artigo do iVCS3** (zenodo.org/records/50358) | **Leitura obrigatória**: descreve como a emulação oficial modela cada módulo, com curvas de knob medidas em 11 pontos numa VCS3 de 1969 (LEMS, Pesaro), mola com allpass dispersivo e atraso de 59 ms, envelope com redisparo a partir da tensão atual, matriz 16×16 |
| **Parker – tese sobre sistemas dispersivos (2013)** e trabalhos de Välimäki sobre mola | Modelagem de reverb de mola |
| **Steven Cook – emulador Csound do VCS3/Synthi A** | Referência antiga, citada pelo iVCS3 |
| **Fritz / Schmitz – conversores exponenciais e compensação térmica** | Entender a deriva e a lei exponencial dos osciladores |
| **Gardner, "The Don Banks Music Box to The Putney", Organised Sound 22 (2017)** | História técnica do projeto e decisões de design (aberto em cambridge.org e no repositório de Canterbury) |

---

## 8. Emulações em software (referências de escuta e de produto)

| Produto | Base | Notas úteis |
| --- | --- | --- |
| **Arturia Synthi V** (2019) | Synthi AKS, "nível de componente" | DSP lead: Stefano D'Angelo (autor de papers sobre a escada Moog). Filtro 18 dB, mola modelada. **Bom candidato a referência de A/B**, como o UAD foi no 1176 |
| **XILS-lab XILS 3** | VCS3 + Sequencer 256 | O SOS achou o ruído mais suave que o original; filtro 12/18/24. XILS mostra comparações de formas de onda com um AKS real |
| **XILS 4** | VCS4 (protótipo: 2 VCS3 num gabinete) | — |
| **apeSoft iVCS3** | **Emulador oficial** (prefácio de Zinovieff); iOS e macOS AUv3 | Manual explica mods e pinos; artigo técnico aberto (seção 7) |
| **EMS Synthi AVS** (EMS Rehberg, 2004) | Synthi A | Antigo, só Windows 32 bits |
| **Cynthia** (NineCows), **KX-Synth-X16**, **Synthia (EFM)** | Inspirados | Grátis; qualidade variável |
| **SYNTHI-JS** (GitHub datatypevoid/synthi-js) | Synthi A em JavaScript (Flocking) | Código aberto; útil como referência de arquitetura e de matriz no navegador |
| **Projeto EMS no VCV Rack** (community.vcvrack.com/t/6901) | Recriação com módulos de terceiros | Lista de medições e peculiaridades (matriz sem buffer = queda de pitch com CVs compartilhados) |
| **Soniccouture "The Attic 2"** | Samples de AKS | Pode servir de amostra de áudio do hardware real |

---

## 9. Clones de hardware e documentação de montagem

| Projeto | O que é | Documentação |
| --- | --- | --- |
| **The Cloney Project** (Alemanha) | Kit de clone fiel do VCS3 ("100 % fiel") | Guias restritos a quem compra (o dono pediu a retirada de material público). Wiki de um montador: diysynth.wiki.dsl-man.de (7 Cloneys montados, lista de problemas 2019, lote LMNC 2025) |
| **LMNC Cloney (2025)** | Lote associado ao Look Mum No Computer | Vídeo "Assembling an EXACT replica of the priceless EMS VCS3" (maio 2025) |
| **Phutney** | Placas clone VCS3/Synthi A | phutney.com; esquemas citados como alternativa |
| **Derek Revell** | Clone com dimensões originais; vendia PCBs | Post MATRIXSYNTH 2010 |
| **DesignSpark (RS Online)** | Série "Building a clone of a VCS3" | rs-online.com/designspark |
| **Yusynth EMS VCF** (Yves Usson) | Filtro fiel ao original + buffers + CV de ressonância | yusynth.net/Modular/EN/EMSVCF; thread de 137 posts no electro-music (ajustes de FET, casamento de diodos, vazamento) |
| **Jürgen Haible – MatrixFX** | Clone pessoal; filtro EMS + HPF | Não publicou o esquema do filtro EMS |
| **Analogue Systems RS-500e / RS-510e** | **Clones licenciados** do filtro (por Steve Gay, ex-engenheiro da EMS, com chave pré/pós-74) e do trapézio + VCA | Manuais em PDF abertos (analoguesystems.co.uk/images/AS\_manuals/RS500E.pdf) |
| **Analogue Systems RS-450** | Gravador de CV baseado no sequenciador do AKS | — |
| **AMSynths AM8071 "Snowfall"** | Escada de diodos discreta | Blog com histórico do filtro |
| **Behringer AKS MINI** | Polifônico, 27 teclas; diz reproduzir os VCOs e o VCF do AKS; reverb digital | Página do produto; sem esquemas |
| **Erica Synths SYNTRX / SYNTRX II** | **Não é clone**: circuito novo, matriz digital | Útil como referência de interface, não de som |
| **Future Sound Systems MTX-8** | Matriz de pinos estilo Synthi | Vídeo loopop |

---

## 10. Vídeos e tutoriais

- **Synthesizer Keith – restauração de um VCS3 com DK1** (abr. 2025): avaliação, reparos, medidor, sample & hold do teclado, rastreamento de pitch e velocidade.
- **Andy Whitmore e Paul Soulsby (Greystoke Studio) – playlist "How to program an EMS Synthi AKS / VCS3"**: sons e efeitos clássicos com o hardware real. **Boa fonte de áudio de referência.**
- **Look Mum No Computer – montagem do Cloney** (maio 2025).
- **Alphalab Audio (Turim) – restauração completa de um AKS de 1975**: matriz revisada, potenciômetros multivoltas, calibração e teclado.
- **Double Heart Audio – sequenciador do AKS após reparo e calibração** (2024).
- **Todd Barton – "Synthi Matrix – What If?"**; **DJjondent – filtro do Synthi**; **Soundgas – AKS** (2025).
- **Voltage Labs – "Recreating Pink Floyd's iconic Synthi AKS sound"** (2026).
- **GriffinBoy – comparação de áudio do filtro** (youtu.be/DFSnDCQUov8).
- **Ask.Video – "Synthi V Explored"** (Rishabh Rajan): tutorial do Synthi V.

---

## 11. Textos de referência e história

- **Sound On Sound – "All About EMS", partes 1 e 2** (Gordon Reid, nov./dez. 2000). A parte 1 é a melhor descrição funcional em texto: shaper de 6 controles, matriz, pinos, escalas de CV, DK1.
- **Sound On Sound – Retrozone VCS3** (Ian Boddy, jan. 1994).
- **Electronic Sound – séries sobre a EMS** (Robin Wood, Tristram Cary, nascimento do VCS3).
- **Muzines – "EMS (Part 2)", Peter Zinovieff** (Sound International, nov. 1978).
- **Manual da Analogue Systems** (trecho reproduzido no MATRIXSYNTH "History of EMS").
- **sequencer.de** (alemão) e thread de busca de esquemas.
- **Modwiggler** – lista de números de série; o antigo "Synthi site" (ems-synthi.demon.co.uk) saiu do ar e pode estar no Wayback.

---

## 12. Lacunas, conflitos entre fontes e o que você precisa obter

**Conflitos a resolver no plano:**

1. **Inclinação do filtro:** 18 dB (pré-74, Handbook, SOS) ou 24 dB (pós-74, Wikipedia). → Clonar o pré-74 como padrão, com o pós-74 opcional.
2. **Tempos do envelope:** a especificação diz On até 2,5 s e Decay até 15 s; o SOS mediu \~5 s e \~60 s. O original varia de unidade para unidade.
3. **Faixa do joystick:** ±1,5 V (Handbook) ou \~±2 V (SOS).
4. **Faixa do oscilador 3:** 0,02, 0,025 ou \~0,04 Hz medidos.
5. **Níveis das ondas:** valores diferentes entre Handbook, SOS, VCV e iVCS3.
6. **Topologia do modulador em anel** (transistores ou diodos): só o esquema resolve.

**Lacunas (não achei publicado):**

- Resposta em frequência **medida** do filtro em hardware real (os papers validam contra SPICE).
- Resposta ao impulso da unidade de mola original (o iVCS3 dá só o atraso de 59 ms; o Handbook dá 25 e 30 ms).
- Espectro do gerador de ruído e curva do knob de colour.
- Curvas dos potenciômetros (o iVCS3 mediu 11 pontos, mas não publicou a tabela).
- Formas de onda reais do shape do osc 1 ("duas variações de senoide"; um livro de Alan Strange sugere que o shape do triângulo é mais simples do que o desenho do manual indica).

**O que você precisa conseguir (como no 1176, numa pasta `docs/fontes/`):**

1. **Manual de serviço do VCS3/AKS com esquemas completos** (página X-VCS3 do Yusynth, se ainda estiver no ar; senão, comprar de um vendedor de esquemas ou perguntar à EMS). **Obtido em 12/12 (13c5a8.pdf na pasta EMS; ver seção 14).**
2. Manual do VCS3 "Putney" e Synthi Educational Handbook (já disponíveis; baixar).
3. Papers: Civolani & Fontana 2008, Zambon & Fontana 2011, GriffinBoy 2026, Giordani & Petrolati (abertos); Fontana & Civolani 2010 (IEEE).
4. Manuais RS-500e e RS-510e (abertos).
5. **Áudio de referência:** um plugin comercial (Synthi V ou XILS 3) renderizado com sinais de teste, mais gravações do hardware real (playlist Whitmore/Soulsby, Soniccouture).

**Atenção legal:** a EMS existe e é dona da marca. Como nos outros clones, nada de nome nem logo no painel. Esquemas pagos ou com direitos ficam fora do repositório (`.gitignore`).

---

## 13. O que isso significa para o prompt

- **Um motor, dois painéis:** VCS3 (com os 2 "alto-falantes" apenas visuais) e AKS (maleta + teclado de 30 teclas de toque + KS de 256 eventos).
- **Módulos a modelar:** 3 VCOs com waveshaper, ruído com colour, modulador em anel, filtro de escada de diodos (pré e pós-74, com e sem slew), shaper trapezoidal com VCA, reverb de mola controlado por tensão, 2 canais de saída com filtro e pan, 2 amplificadores de entrada, joystick, medidor e matriz 16×16 com resistores reais (pinos branco, vermelho e verde, **sem buffer**, opcionalmente "com mod de buffer").
- **Ordem sugerida de dificuldade:** matriz e roteamento → osciladores → envelope → filtro (método de Civolani/Fontana + redução de 2026) → anel → mola → KS.
- **Decisões para você tomar no plano:** pré-74 ou pós-74; quanto de instabilidade e deriva incluir (com chave para "afinado"); quais mods oficiais incluir; mapeamento MIDI dado o 0,32 V/oit; referência de A/B (Synthi V ou XILS 3).
- **Stack:** a mesma do Breu1176 (JUCE, CMake, VST3 + Standalone, Windows e macOS via GitHub Actions), a menos que você queira outra.

---

## 14. Análise da pasta EMS e da pesquisa do ChatGPT

A pasta trouxe o item que faltava: o manual de serviço da EMS com os esquemas completos do Synthi A/VCS3. Transcrevi os valores de todos os blocos analógicos na aba Esquemas transcritos. São 86 arquivos e 28 links; abaixo, o que cada um é, o que acrescenta, o que muda nos conflitos e o que não consegui consultar.

### 14.1 Inventário dos arquivos

| Arquivo | O que é | Uso no projeto |
| --- | --- | --- |
| `13c5a8.pdf` | **Manual de serviço Synthi A/VCS3 + DK1/2 + KS**, EMS Cornwall, 60 p. (cópia ManualsLib): alinhamento em 12 etapas, especificações, 12 esquemas analógicos a 300 dpi, descrição do KS | **Fonte nº 1 do circuito.** Transcrito |
| `ems-synthi-aks-circuit-diagrams-and-service-manual.pdf` | Esquemas e layouts **só do KS** (EMS of America, Williamsburg), 88 p. `ems-synthi-aks-service-manual.pdf` e `…-481665.pdf` são o mesmo arquivo | Lógica do sequenciador |
| `EMS-VCS3-schema.pdf` | Digitalização Yusynth dos 10 esquemas (só o Osc 1 em alta resolução) | Conferência |
| `EMSVCS3-UserManual.pdf`, `ems-vcs3-owners-manual.pdf`, `vcs3m.pdf`, `baea31.pdf` | Manual do VCS3, 48 p., em quatro digitalizações | Tabela dial × frequência, impedâncias da matriz |
| `1970_ems_synthi_users_manual.pdf` = `EMSSynthi-UsersManual.pdf` + 23 JPG `EMS_Synthi_manual_*` | Manual do Synthi, 25 p. (os JPG são as mesmas páginas) | Especificações do Synthi |
| `3a6953.pdf`, `6ead64.pdf` | Manual do Synthi VCS3 (ManualsLib, 27 p.) | Redundante |
| 3 PDFs do *Educational Handbook* | Mesmo conteúdo (Grogono, 1972) | Já usado |
| `Giordani_Petrolati.pdf`, `ICSC2015_Proceedings_v1.0.pdf` | Artigo do iVCS3 (o segundo são os anais inteiros) | Arquitetura DSP de referência |
| `Synthi_V_Manual_1_0_1_EN.pdf` | Manual do Arturia Synthi V | Ideias de recursos; não revela o DSP |
| `AKS_CV_unit_Manual.pdf` | Interface CV/gate para o KS (Digitana) | Escala 0,32 V/oit do KS |
| `synthi_a.pdf` | Kit de buffers da matriz (LM358) | Modo "matriz com buffer" |
| `VCS3_Card_build_notes.pdf` | Placa "VCS3 Card" para Buchla 208 (osciladores e ruído no estilo EMS) | Calibração de forma e ruído |
| `VIntageSystems.pdf` = `vintage-synths-…pdf` | Ficha "Vintage Synths" (1992): \~550 VCS3 e \~850 Synthi A/AKS fabricados | Histórico |
| `TAB101.pdf`, `PA234*.gif` | Folhas de dados (quarteto casado do anel; amplificador GE de 1 W) | Componentes |
| `vcs3out.gif`, `vcs3psu.gif`, `ks.gif` | Redesenhos de Graham Hinton | Conferência |
| `diode-VCF-sch.gif` | Filtro de diodos de DIY (CA3046, ±15 V), **não é da EMS** | Não usar |
| `EMS ChatGPT.pdf` | Sua pesquisa no ChatGPT, 41 p. (imagem; li por OCR) | Ver 14.4 |
| Fotos (22 arquivos) | Painéis, matriz, interiores, folhetos | Ver 14.5 |

### 14.2 O que os novos documentos acrescentam

- **Calibração do dial (manual do VCS3).** Os osciladores 1 e 2 sobem 1,5 oitava por divisão (±2 %). Valores com a unidade bem calibrada (extremos fora da tolerância):

| Dial | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Osc 1 e 2 (Hz) | (0,6) | 1,7 | 4,7 | 11,6 | 32,7 | 92,5 | 261,6 | 740 | 2.093 | 5.920 | (16.750) |
| Osc 3 (Hz) | (0,015) | 0,043 | 0,122 | 0,344 | 0,975 | 2,76 | 7,82 | 22,2 | 62,5 | 177 | 500 |

- **Eletricidade da matriz (manual do VCS3):** toda entrada de módulo tem 10 kΩ; toda saída tem de 300 Ω a 3 kΩ, conforme o knob de nível; o pino tem 2,7 kΩ; capacitância entre fileiras \~50 pF; há diafonia em agudos para entradas vazias, 12 dB menor quando a entrada está ocupada. Com esses números o plugin pode calcular a matriz como rede de resistores, sem adivinhar. O Synthi V tem um modo "Vintage" de matriz com diafonia e perda entre pinos vizinhos.
- **O que os esquemas mostram (detalhes na outra aba):**
  - O modulador em anel é uma **célula de Gilbert a transistores** (TAB101 + par 2C746), não um anel de diodos.
  - **Três "VCAs" são JFETs** usados como resistor variável: o do envelope (2N5461), os dois canais de saída (2N5163) e o mix do reverb (2N5163). A não linearidade e o vazamento deles fazem parte do som.
  - O filtro desenhado é o **pré-1974**: escada de 1N4148 com quatro capacitores de 0,1 µF; a Response é um JFET na realimentação.
  - Osc 1 e 2 usam par casado 2C746 no conversor exponencial e capacitor de 15 nF; o **Osc 3 usa transistores comuns e 1 µF**, o que explica sua deriva maior.
  - Os trilhos são **+12 V / −9 V**, e é isso que define onde cada estágio satura.
- **Formas de onda reais:** o projeto Le Synthé V5 (Pierre Couprie, Max/MSP, licença CC BY-NC) traz quatro ciclos únicos gravados de um VCS3 (AIFF, 44,1 kHz). A "senoide" é assimétrica (pico em \~22 % do período), o triângulo é assimétrico e a quadrada cai inclinada (provavelmente acoplamento AC da gravação). As notas do VCS3 Card confirmam que o triângulo tem amplitude menor que as rampas e não fica negativo, e que a quadrada vira uma linha nos extremos do Shape.
- **Defeitos e ajustes de quem montou clones (wiki do Cloney, lotes 2019 e 2025):** C70 do Osc 3 de 330 pF para 1 nF contra instabilidade; R148 entre 10K e 18K define On/Off; a lâmpada do envelope vaza para os VCOs (troca por LED); alvo de rejeição do anel \~60 dB; capacitores de afinação casados a 1 % em silver mica ou C0G; resistores de forma selecionados (27K–36K) para centralizar o Shape em 5. Servem de lista de "o que varia entre unidades".
- **Versões:** a passagem do Mk1 ao Mk2 foi no início de 1972, com fonte redesenhada para alimentar o KS (analogpolyphonic). O redesenho de Hinton marca os amplificadores de saída antigos como exclusivos do VCS3 Mk1 e do Synthi A Mk1.
- **KS:** memória de 256 palavras de 6 bits (5 bits de nota, 1 de gatilho do envelope), DAC de 5 bits, 30 teclas, pads de gravação, reprodução, aleatório e transposição. Dá para modelar como lógica digital exata.

### 14.3 Conflitos: o que mudou

| Tema | Antes | Agora |
| --- | --- | --- |
| Topologia do anel | Transistores ou diodos? | **Transistores** (célula de Gilbert), pelo esquema |
| Filtro 18 ou 24 dB | Duas versões | O esquema do manual de serviço é o **pré-74 (18 dB)**; o pós-74 é 100 Ω + 0,1 µF a mais na base da escada |
| CV externo pelos amplificadores de entrada | SOS: dobrar (0,64 V/oit) | **0,16 V/oit**: o manual do VCS3 diz isso e o esquema mostra ganho ×2,1. O manual do Synthi e o SOS escreveram "dobrar" por engano |
| Faixa do joystick | ±1,5 V (Handbook) × ±2 V (SOS) | **±2 V** nos manuais do VCS3 e do Synthi; o Handbook fica isolado |
| Osc 3 mais lento | 0,02 / 0,025 / 0,04 Hz | Tabela de fábrica: 0,043 Hz no dial 1 e \~0,015 Hz no 0 ("varia de unidade para unidade") |
| Tempo On do envelope | 2,5 s (especificação) × \~5 s (SOS) | Synthi 1970 diz 2 s; VCS3 diz 2,5 s; o **procedimento de calibração exige ≥ 4 s** e Decay > 15 s. A unidade real passa da especificação |
| Tensão do trapézio | ±3 V | VCS3: −3 V (On) a +3 V (Off). Synthi: −3 V a +4 V |
| Colunas A e B da matriz | — | Synthi A **confirmado por foto**: A = saída 1, B = medidor, C = saída 2. VCS3 Mk1 parece trocar A e B (manual + Hinton). **Falta foto da matriz de um VCS3 Mk1** |

### 14.4 A pesquisa do ChatGPT

O PDF tem 41 páginas e acrescenta pouco em fonte técnica: quase tudo já estava aqui ou na pasta. Traz três coisas úteis.

- **Fontes que eu não tinha:** Echoschall e o arquivo EMS do Magnus (folhetos em inglês e alemão), OES A/V Archive e SynthWizards (esquemas por subsistema), whitefiles.org (manual do Synthi), Vintage Synth Patch Sheets (folhas de patch de Synthi A, AKS, VCS3 Mk1 e Mk2), vídeo do canal inSynthesis sobre *On the Run* (diz que a saída de pitch do KS entra numa linha diferente da de um sequenciador externo) e os patches do projeto VCV (On the Run, Bass Drone, Vocal Flute e outros), úteis como testes de aceitação. **Consultadas em 12/12: ver 14.8.**
- **Decisões suas registradas lá:** Windows e macOS, Ableton, fidelidade máxima e painel fiel ao original ("faithful"). A arquitetura recomendada (C++, JUCE, CMake, VST3 + Standalone, motor compartilhado com configuração própria para cada instrumento) é a mesma do Breu1176.
- **Uma ressalva que eu adoto:** distinguir o comportamento normal de fábrica dos defeitos de unidades velhas (hum, contatos sujos, capacitores secos).

### 14.5 Imagens: o que serve e o que falta

Para o painel realista e para ler controles e escalas, as fotos da pasta resolvem só a matriz do Synthi A.

| Imagem | Resolução | Serve para |
| --- | --- | --- |
| Matriz do Synthi A (`1SrTmnP8…jpg`) | 3101×3359, frontal | **Matriz completa e legendas** — boa para o painel |
| Synthi A/AKS (`EMSSynthiAKSMk1_9792.avif`) | 2016×1512, em ângulo | Cores e tipos de knob; não dá para recortar |
| Folheto do AKS com legendas (`EMS_SyntiAKS_sheet_1_200.jpg`) | 1677×2338 | Nomes de controles |
| VCS3 frontal (`50578724…jpg`, `images (3).jpg`) | 500 e 422 px | Insuficiente |
| Interiores (Putney 3024×3024, `EMS_Synthi_AKS_JL_06`, `7.jpeg` e outras) | Variadas | Placas e alto-falantes; não entram no painel |
| Folhetos amarelos da EMS | \~670×955 | Texto de especificação |

**Preciso destas imagens** (frontais, retas, ≥ 3000 px, luz uniforme):

1. Painel inteiro do **VCS3**, superior e inferior. Diga qual versão será a referência: Mk1 "Putney" ou Mk2 "Synthi VCS3 II".
2. Painel inteiro do **Synthi AKS**, de frente.
3. **Tampa do AKS** com o teclado de toque e os pads do KS.
4. Matriz de um **VCS3 Mk1**, para fechar a questão das colunas A e B.
5. Detalhes: um knob de cada cor com a escala 0–10, o dial vernier dos osciladores, o medidor, o joystick, o botão Attack com a lâmpada, pinos branco, vermelho e verde, e a madeira do VCS3.

Boas fontes são o Wikimedia Commons (licença livre) e acervos de museu. Fotos com direitos autorais servem só de referência: o painel deve ser redesenhado, sem logo nem nome da EMS.

### 14.6 O que não consegui consultar

| Item | Motivo |
| --- | --- |
| Vídeos do YouTube `JFXUbHbmB3M` e `VojaCSJoaAM` | O YouTube bloqueou o acesso automático; também não consigo assistir a vídeos. Preciso pelo menos do título e do canal |
| Dois vídeos do tutorial francês (Synthtopia → Vimeo de deb76) | O perfil no Vimeo não lista os vídeos sem login; li só a descrição no Synthtopia |
| Página do projeto VCS3 de Thomas (QMUL) | Projeto DIY de clone do VCS3 de um autor chamado Thomas, hospedado no servidor de física da Queen Mary University of London (monopole.ph.qmul.ac.uk), citado no wiki do clone do Synthi A. O servidor não responde e o Web Archive bloqueia o acesso automático |
| Documentação oficial do Cloney | Fechada ao público a pedido do dono; li só o wiki do montador |
| Respostas no link do ChatGPT | O link mostra só as suas mensagens. A última ("preferência visual: faithful") não tem resposta no PDF |
| Lógica do KS componente a componente | Não transcrevi as portas TTL; li índice e textos |
| Trechos ilegíveis | Resolvidos em 12/12 com a digitalização Yusynth: R203 = 1K; C59/C65 = 15 nF nas duas digitalizações; C63 sem valor impresso (provavelmente 1 nF); C66 provavelmente 330 pF |
| PDFs só de imagem | Li por OCR (manuais do VCS3 e do Synthi, PDF do ChatGPT); números importantes foram conferidos na imagem |

### 14.7 Versão de referência: VCS3 Mk2 (Synthi VCS3 II)

**Decisão: o VCS3 do plugin será o Mk2.** É a versão com mais documentação, e o circuito dela é o mesmo do Synthi AKS.

- A página oficial de produtos da EMS (Hinton e Wood) descreve o Synthi VCS3 II, de 1973, como igual ao Mk1 exceto por três mudanças: Prestopatch acrescentado, layout da matriz alterado e parte do circuito alterada. O Synthi A usa "a mesma especificação e as mesmas placas do VCS3" ([EMS](https://emssynthesisers.co.uk/emsprods.html)).
- O manual de serviço transcrito é o "Synthi A/VCS3" da fase Mk2: fonte do Synthi A, mapa de matriz igual ao da foto do Synthi A e nota de revisão de dezembro de 1972 no Osc 2. Um motor serve aos dois plugins; muda só o painel.
- Um autor de folhas de patch no fórum VCV confirma que o Mk2 difere do Putney principalmente na matriz e que patches publicados para um não valem direto no outro ([VCV](https://community.vcvrack.com/t/patchbooks-and-patchbook-blanks/19460?page=2)).
- Para o Mk1 há o manual do usuário do Putney, o redesenho de Hinton das saídas antigas e a fonte "versão a". Faltam a matriz do Mk1 em foto e o restante do circuito antigo.
- O que se perde: as diferenças sonoras do Mk1 (saídas e fonte antigas, matriz diferente). Podem entrar depois como variante, se aparecer documentação.

O mesmo site da EMS traz dados do KS que entram na especificação: 30 teclas sensíveis à dinâmica, saídas de pitch em tempo real e do sequenciador, 256 passos de 6 bits, sequência de 700 ms a 100 s e transposição. As 30 primeiras unidades do AKS tinham um teclado resistivo diferente; as seguintes, o teclado capacitivo azul.

### 14.8 Fontes citadas pelo ChatGPT

| Fonte | O que é | Situação |
| --- | --- | --- |
| Arquivo EMS do Magnus | Folhas de dados, folhetos, manual do Synthi e fotos | É de onde vêm os JPG `EMS_Synthi_manual_*` e `EMS_Syn*_sheet_*` da pasta; nada novo |
| Echoschall | Folhetos EMS em inglês e alemão | Mesmo conteúdo dos folhetos da pasta |
| SynthWizards | Esquemas por subsistema (oscilador, envelope, VCA, fonte, KS, anel, VCF) | Mesmos desenhos do manual de serviço já transcrito |
| whitefiles.org | Manual do Synthi | Igual a `1970_ems_synthi_users_manual.pdf` |
| Folhas de patch (fórum VCV) | Folhas de patch do VCS3 Mk1 e Mk2 | Útil para os testes; confirma a mudança de matriz |
| Digitana (AKS CV unit) | Interface CV/gate | Já na pasta |
| Vídeo inSynthesis (*On the Run*) | Tutorial em vídeo | Não consigo assistir; a ideia útil (pitch do KS entra numa linha própria) já está registrada |

### 14.9 Documentos novos (13/12): procedimento de calibração da fábrica e páginas do Cloney

**O que chegou.** `EMS SM.pdf` (10 páginas, texto) é o procedimento de teste e calibração da própria EMS, bloco a bloco. As páginas do wiki diysynth (DSO) trazem a lista de problemas do lote Cloney 2019 (com o mesmo procedimento da EMS copiado e um checklist resumido de 49 passos), o lote LMNC 2025, as notas do clone do Synthi A e a página geral do Cloney, que tem fotos de 4032 × 3024. `Cloney 01.pdf` e `Cloney 02.pdf` são impressões em imagem das páginas do Cloney e do lote LMNC, sem conteúdo novo.

**Por que o `EMS SM.pdf` importa.** Ele dá os valores-alvo de fábrica que viram testes automáticos do plugin. Em vez de calibrar "de ouvido", o plugin pode ser medido contra estes números:

| Bloco | Valor-alvo de fábrica |
| --- | --- |
| Fonte | +12 V e −9 V (±0,1 V); o −9 V é derivado do +12 V; ruído e ronco < 5 mV, 100 Hz de ripple visível na saída |
| Osc 1 | dial 6 = 261 Hz; dial 8 = **2088 Hz** (erro máximo de uma divisão); seno e rampa ≈ 1,5 Vpp; seno bom com Shape em 5; 0,32 V/oit; forma da rampa não ajustável |
| Osc 2 | dial 6 = 261 Hz; dial 8 ≈ 2088 Hz; dial 10 ≥ 10 kHz; pulso 2 Vpp; rampa 3,5 V; formas **não simétricas em torno de 0 V** |
| Rastreamento Osc 1 × Osc 2 | de 261 Hz a \~2 kHz com no máximo 3 batimentos por segundo; uma curva V/f "torta" vem de par casado desigual |
| Osc 3 | dial 8 = 63 Hz; dial 10 = 500 Hz; dial 0 = período > 20 s; \~6 Vpp e 5 Vpp; triângulo e quadrada com Shape em 5; também não simétrico |
| Ruído | ≈ 3 Vpp com Colour em 5 |
| Filtro | auto-oscila só com Response acima de 5, em qualquer frequência; oscilação ≈ 1,5 Vpp, quase senoidal; Frequency 5 = 261 Hz; faixa de \~10 Hz a 12 kHz; ruído < 5 mV abaixo da oscilação |
| Anel | saída com o dobro da frequência quando as duas entradas recebem o mesmo sinal; rejeição ≈ 60 dB (10 mVpp para 1,5 Vpp de entrada); a entrada A deriva com a temperatura, a B não |
| Envelope | trapézio repetindo a \~90 % da frequência máxima (o checklist do Cloney diz **65 Hz**); On máximo ≈ 5 s (mínimo 4 s; 2,5 s quando recicla sozinho); Decay > 15 s e recicla no fim; recicla com Off em 5, **não** recicla com Off acima de \~7 (10 = manual); vazamento ≤ 5 mV; com Attack pressionado a saída ≥ entrada |
| Reverb | seco com Mix em 0, reverb crescente a partir de 2; o amplificador do reverb deve ceifar de forma simétrica |
| Saídas | com nível 5.0.10.5: \~1 Vpp por canal, canais dentro de 20 % entre si; ≥ 2,5 Vpp antes de ceifar (nível \~6); vazamento ≤ 5 mVpp; Pan só age nas saídas de sinal; joystick com tolerância de 20 % |
| Entradas | ganho de linha ×2 (2 Vpp → 4 Vpp); ganho de microfone ×100 (50 mV → 5 Vpp); offset DC ≤ \~200 mV |
| Medidor | zero no centro na posição Control Voltages; proporcional na posição Signals |

**Conflitos e correções.**

- O dial 8 dos osciladores 1 e 2: o manual do usuário diz 2093 Hz (três oitavas exatas acima de 261,6 Hz); a fábrica calibra para 2088 Hz. A diferença é de \~4 cents. Proposta: usar 2088 Hz como alvo de calibração e aceitar a escala de 0,32 V/oit como aproximada.
- O Osc 3: a tabela do manual dava 62,5 Hz no dial 8; a fábrica pede 63 Hz. Equivalentes na prática.
- C59/C65 = 15 nF continua valendo para o original. A nota do Patrick confirma que o "1 nF" é escolha dele nos Cloneys para acertar 261/2088 Hz com os verniers do clone (capacitores de mica, poliestireno ou C0G, pares casados a 1 %). Não muda o modelo.
- C70: 330 pF → 1 nF é correção de fábrica (instabilidade em Q99–Q101 que fazia o Osc 3 vazar para os Osc 2 e 1). Vale modelar o vazamento do Osc 3 para o Osc 2 como opção de "vintage", dependente do Shape do Osc 3.
- R148 (10K–18K) e o Vp de Q45 (3,5–4,0 V) definem os tempos On e Off do envelope: confirma que esses tempos variam de unidade para unidade, bom candidato a parâmetro de "tolerância de componentes".
- R288 = 1 MΩ entre os emissores de Q44 e Q45 impede o filtro de travar (latch-up); o plugin não precisa disso, mas o modelo deve evitar o estado travado.
- Meter: R173 e R174 aparecem trocados na serigrafia do Cloney. Não afeta o original.

**Imagens.** A página do Cloney tem uma foto quase frontal do painel completo de um VCS3 Mk2 (clone, 3024 × 4032), com todos os rótulos, escalas (Osc 1 e 2 de 1 Hz a 10 kHz; Osc 3 de 0,05 Hz a 500 Hz), as letras A–P das colunas e os números 1–16 das linhas da matriz. Serve como referência de layout e de legendas. Não serve como textura final: o clone traz o nome "The Cloney Project" e a foto tem leve ângulo e reflexos. As outras fotos mostram o interior, as placas e a traseira.

**O que isto muda no prompt.** Acrescentar uma etapa de "calibração de fábrica": o Claude Code deve escrever testes que meçam, no motor do plugin, cada valor da tabela acima, com a mesma tolerância da EMS, antes da comparação de escuta.

### 14.10 Fotos novas (12/12)

**O que chegou.** 31 fotos em AVIF:

- VCS3 "Putney" número de série 254: vista geral, closes do painel superior em duas metades (\~1400 × 1800), painel inferior quase frontal (2400 × 1563), traseira com conectores e tampa.
- VCS3 número de série 1024: vista geral.
- Synthi AKS número de série 4355: 19 fotos até 3504 × 2336, com o painel quase frontal, a tampa do KS (teclado de 30 notas e sequenciador), closes da matriz e da tira de pinos.
- Interior de um VCS3 com as três placas.

**Bastam?** Sim, como referência para desenhar o painel. Mostram a disposição dos controles, as escalas de 0 a 10, as cores dos knobs do Synthi, o dial vernier, o medidor, o joystick, a lâmpada do Attack, os conectores e o teclado KS. Não servem como textura final: várias têm marca-d'água da loja ("©2022 Soundgas") e direitos autorais de terceiros, e todas têm leve perspectiva. A proposta é redesenhar o painel em vetor a partir delas, sem nome nem logotipo da EMS.

**O que as fotos acrescentam à documentação.**

- **Matriz, colunas A e B.** No VCS3 nº 254 a coluna A é o Meter e as colunas B e C são as saídas 1 e 2, igual ao Mk2 (foto do Cloney). No Synthi AKS a ordem é saída 1 (A), Meter (B) e saída 2 (C). **\[Corrigido em 14.11: a diferença é entre dois layouts de matriz, e o do Synthi parece ser também o do VCS3 Mk2.\]**
- **Painel do Synthi.** No topo ficam fones estéreo, osciloscópio, saídas de sinal esquerda e direita, saídas de controle 1 e 2, o conector do teclado, entradas de nível alto 1 e 2 e entradas de microfone de 600 Ω. Há chaves de mute por canal, a do medidor (Control Voltages / Signal Levels) e dois alto-falantes.
- **Prováveis modificações no AKS nº 4355.** Uma chave sem legenda ao lado de cada oscilador, uma placa "Portamento" e uma placa "HF/LF" no oscilador 3. São placas sobrepostas, com acabamento diferente. Não copiar sem confirmação em outra unidade ou no manual. O KS tem controle de portamento, mas no padrão ele fica na tampa.

### 14.11 Mais fotos (12/12) e os dois layouts da matriz

**O que chegou.** Nove imagens:

- dois VCS3 "The Putney" de frente: um em foto de estúdio e o nº 1024, este muito modificado (knobs e chaves extras, placa de trapézio bipolar, chave KBD/OFF/EXT);
- dois Synthi AKS de frente, sem a tampa;
- um close da matriz de um Synthi;
- uma placa original;
- o tanque de mola do reverb;
- uma placa de clone DIY (CA3046/CA3096/TL074, não é EMS);
- a tela do Arturia Synthi V;
- um patch no VCV Rack.

As quatro fotos frontais são as melhores referências de painel até agora.

**Os dois layouts.** Juntando todas as fotos, existem dois layouts de matriz, e eles diferem nas linhas 1–4 e nas colunas A–C:

|  | Layout 1 (todos os VCS3 "Putney" das fotos e o Cloney) | Layout 2 (todos os Synthi das fotos) |
| --- | --- | --- |
| Linhas 1–2 | Oscilador 1: seno e rampa | Saída do canal 1 e saída do canal 2 (realimentação) |
| Linhas 3–4 | Oscilador 2: quadrada e triângulo | Oscilador 1 (linha 3) e oscilador 2 (linha 4), uma linha cada |
| Linhas 5–16 | Iguais nos dois: oscilador 3, ruído, entradas 1 e 2, filtro, trapézio, envelope, anel, reverb e joystick | Iguais |
| Colunas A, B e C | Meter, saída 1, saída 2 | Saída 1, Meter, saída 2 |
| Colunas D–P | Iguais nos dois | Iguais |

**Qual é o do VCS3 Mk2.** Três indícios apontam para o Layout 2:

- o manual de serviço que transcrevemos (fase Mk2) liga as saídas dos canais em PB1/PB2 (linhas 1 e 2) e o medidor em PB18 (coluna B);
- o procedimento de fábrica (`EMS SM.pdf`) diz que nas máquinas Mark II as duas saídas do oscilador 2 são somadas antes de entrar na matriz, o que dá uma linha por oscilador;
- a nota de Graham Hinton põe a saída de controle do canal 1 na coluna B "só no VCS3 Mk I e no Synthi A Mk I".

Conclusão: o Layout 1 é o do VCS3 Mk1; o VCS3 Mk2 adotou o Layout 2, igual ao do Synthi. Isso corrige a 14.10 e volta à hipótese original (troca entre Mk1 e Mk2), agora com mais evidências.

**Consequências para o plugin.**

- Com o VCS3 Mk2 como referência, os dois painéis usam a mesma matriz (Layout 2). Um motor de som e um mapa de matriz.
- Falta uma foto da matriz de um VCS3 Mk2 que confirme isso. Todas as fotos de VCS3 que temos são de unidades "Putney" no Layout 1.
- Opção: oferecer o Layout 1 como modo "Mk1". O motor é o mesmo; só mudam as linhas 1–4 e as colunas A–C.

**O AKS nº 4355 pode ser um clone (observação do Pedro).** As duas outras fotos frontais de Synthi AKS não têm a chave ao lado de cada oscilador, nem a placa Portamento, nem a placa HF/LF. Pelas fotos não dá para saber se o nº 4355 é um clone ou um original modificado: a serigrafia "Made in England by E.M.S. (London) Ltd" também aparece em clones. Na prática, a decisão é a mesma nos dois casos. As referências do painel do Synthi passam a ser as duas outras fotos. O nº 4355 fica só como referência da tampa do KS e do acabamento da maleta, e mesmo assim deve ser conferido com o manual.


---

# Esquemas transcritos

# Esquemas transcritos — VCS3 / Synthi A

Fonte: `13c5a8.pdf` (ManualsLib, "EMS Synthi A Service Manual", compilado pela EMS Ltd, Trendeal Vean Barn, Ladock, Truro), páginas digitalizadas a 300 dpi (2496×3508). Conferência cruzada: `EMS-VCS3-schema.pdf` (digitalização Yusynth, mesmos desenhos, resolução menor exceto Osc 1).

Legenda: `?` = leitura incerta na digitalização; valores entre colchetes são observações minhas. "PB n" = ponto do patchboard (matriz). "B n"/"C n" = pino do conector da placa B/C. Tensões anotadas a lápis no desenho (medidas com AVO) estão marcadas como "V:". Transistores: 2N5172 / BC169C (NPN), 2N4288 / BC258B (PNP), ME9002 (NPN rápido, = 2N706), 2N5163 / 2N5461 (JFET), 2C746 (par casado), TAB101 (quarteto de transistores casados do anel). DK10 = diodo de germânio.

## Oscilador 1 — placa C (página 23 do PDF)

Blocos rotulados: antilog frequency control summer · ramp integrator · hysteretic switch · triangle-to-sine shaper.

- **Somador/expo:** PR15 100K (FREQ TRIMMER, entre +12/−9), R178 220K, R179 12K 2%, R180 47K 2%, R176 1K 2%, R301 220K, R305 47 Ω, C57 1 nF (1Kp), Q61 2N4288, Q59/Q60 **2C746** (par casado, conversor exponencial), R182 1K2. Entradas: C26 ← VR15 10K lin "Osc 1 Freq" (+12/−9) e PB25 (coluna de CV de frequência); C22 ← R290 "S.O.T. 2% M.O." \[selecionado no teste\].
- **Integrador de rampa:** C59 **15 nF** \[confirmado nas duas digitalizações (EMS Cornwall e Yusynth de alta resolução). As notas do Cloney falam em capacitores de afinação de 1 nF; devem se referir a C57 (1 nF, no conversor exponencial) ou ao projeto do clone, não ao integrador\], Q62 **ME9002**, Q63 2N5172, Q64 BC169C, Q65 BC169C, C58 33 pF, R183 120K, R181 68K, R184 8K2, R185 4K7.
- **Chave histerética (Schmitt):** Q66 2N5172, Q68 2N4288, Q67 ME9002, D30 DK10, D32 1N4148, D33 DK10, R186 8K2, R191 10K, R187 10K, R189 470, R194 2K7, R192 22K, R188 47K, R190 2K7, R193 10K, R19? 9K1, Q69 2N4288, C1 33 pF.
- **Ajuste de forma da senoide:** PR17 10K ("∿ SHAPE"), R195 5K6, R196 8K2.
- **Formador triângulo→senoide:** Q70/Q71 2N5172 (par diferencial), R197 68K, R200 15K, R199 22K, R201 47K, R202 5K6, R204 10K, R203 1K \[lido na digitalização Yusynth de alta resolução\], Q72 2N4288, D34–D41 1N4148 (rede de diodos), R206 68K, C62 1 nF, R207 27K, R205 2K7, R208 220.
- **Painel:** VR15 10K lin (Freq), VR38 10K lin (Shape, +12/−9 → C10), VR13 5K log (nível da rampa, C24), VR14 5K log (nível da senoide, C23). Saída para a matriz: R292 3K3 e R293 2K7 → PB3 (linha 3 = Osc 1).
- &#91;A rampa é gerada por integrador + Schmitt; a senoide vem do triângulo por formador a diodos, e o SHAPE do painel desloca o ponto de simetria — por isso a "senoide" assimétrica vista na gravação do LeSyntheV5.\]

## Filtro/Oscilador — placa B (página 17; desenho "VCS 3/1553/CCT 5")

Blocos: antilog freq. control summer · ladder filter / signal phase splitter · F.E.T. feedback control · differential signal amplifier.

- **Somador/expo:** VR3 10K lin "Fil/Osc Freq" (+12/−9) → R75 82K → B14; PR6 100K ("FREQ SET") → R74 47K; PB30 → B20 → R76 10K (entrada de CV de frequência); R77 1K; Q20 2N5172; R79 4K7; C31 10 µF 16 V; Q21 2N4288; R78 1K8; C54 10 nF; R80 1K (V: 8 V no nó).
- **Escada:** Q23 2N5172 no topo (V: 7,5 V no emissor), R82 150K; diodos **D10–D23 todos 1N4148** — 3 diodos em cada ramo no topo (D10–D12, D17–D19) e 4 pares com capacitores (D13–D16 / D20–D23); **C33–C36 todos 0,1 µF** entre os ramos; par diferencial na base **Q22/Q25 2N5172** (V: 4,75 e 4,6 V); R83 27K, C32 16 µF 10 V (V: 1,5 V); Q24 2N5172 (fonte de corrente), R85 2K2, R86 1K5. Entrada de sinal: PB24 → B17 → R84 8K2 / R81 8K2.
  - &#91;Este desenho tem 4 capacitores na escada: é a versão **pré-1974 (18 dB/oit)**. A mod pós-74 descrita por um montador do Synthi A acrescenta 100 Ω + 0,1 µF na base da escada ("5º polo").\]
- **Realimentação (Response) por JFET:** Q26 **2N5163** (nota a lápis: "Q26 2,5–3,5 V \[Vp\] ou >1,5 e ajustar R89"); R89 220K; R90 220K → B15 ← VR2 10K lin "Fil/Osc Response" (0 V/−9 V); C38 47 nF; R91 1K8; R238 1M; C37 100 µF 12 V; R87 100K; R88 22K (V: 1,75 V).
- **Amplificador diferencial de saída:** Q27, Q28 BC169C; Q29, Q30 2N4288; Q31 2N5172; R92 15K, R94 15K, R93X 10K, R93 68K, R95 68K, R96 2K7, R97 470, R98 2K7, R99 15K, R100 68K, R101 470, R102 2K7, C39 16 µF 10 V, C40 10 µF 16 V. Saída: VR1 5K log "Fil/Osc Level" → B19 → matriz (linha 10). V: 8,5 / 9,25 / 10,1 / 5,75 V em nós do amplificador.
- Notas a lápis: "2,5–3,0 RED; 3,5–4,0 ORANGE" \[código de cor do Vp do JFET\]; "voltages measured @ osc 250 c/s, AVO 25 V DC".

## Oscilador 2 — placa C (página 25)

Blocos: anti-log frequency control summer · integrator · hysteretic switch · D.C. shifter · rectifier · square wave output. Nota de revisão no canto: "R225 was 12K, R227 was 15K — Nov 2.8.72". Nota no topo: "all 2N5172 … BC169C" \[intercambiáveis\].

- **Somador/expo:** PR19 100K (FREQ TRIM), R211 220K, R212 12K 2%, R213 47K 2%, R209 1K 2%, R300 220K, **PR20 100 Ω "TRACKING PRESET"** \[ajuste da lei exponencial — o Osc 3 não tem\], Q74/Q75 **2C746**, Q76 2N4288, R214 68K, R215 1K2. Entradas: C6 ← VR19 10K lin "Osc 2 Freq"; PB26 (coluna de CV); C2 ← R291 S.O.T. 2% M.O. \[Cloney: R291 entre 8K e 22K pode ser preciso para 2088 Hz\].
- **Integrador:** **C65 15 nF** \[mesma leitura do Osc 1, o que reforça 15 nF\], C63 sem valor impresso \[provavelmente 1 nF, como C57 no Osc 1 e C67 no Osc 3, que ocupam a mesma posição\], C64 33 pF, Q77 ME9002, Q78 2N5172, Q79 BC169C, Q80 BC169C, R216 120K, R217 4K7.
- **Chave histerética:** Q81 ME9002, D43 1N4148, D44 DK10, R218 10K, R219 8K2, R220 22K, R221 12K, R222 2K7, R223 5K6, Q82 2N4288.
- **Deslocador DC / forma (Shape):** R225 15K, R228 18K ("WAVEFORM SHAPE ADJUST", selecionado), R226 36K ("WAVEFORM SHAPE ADJUST", selecionado), R224 8K2, R227 27K, R229 8K2, R230 1K8, Q83/Q84 2N5172 (par diferencial), Q85 2N4288, C66 330 pF provável \[o primeiro algarismo está coberto por um círculo a tinta; o equivalente no Osc 3, C70, é 330 pF\]. Painel: VR18 10K lin "Osc 2 Shape" (+12/−9 → C1).
- **Retificador e saída quadrada:** Q86 2N4288, Q87 2N5172, Q88 2N5172, Q89 2N5172, R231 2K7, R232 27K, R233 15K, R234 33K, R235 470, R236 2K7, R237 10K, R238 36K, R239 3K9, R240 2K2, R241 8K2, R242 470, R243 2K7.
- **Painel/saídas:** VR16 5K log (nível do triângulo, C4), VR17 5K log (nível da quadrada, C3); R294 2K7 + R295 2K7 → PB4 (linha 4 = Osc 2).
- &#91;O triângulo do Osc 2 vem de um retificador de onda completa aplicado à rampa: daí "triângulo ↔ rampa" no controle Shape. As notas do Cloney (lote 2025) e do VCS3 Card dizem que é comum precisar de resistor selecionado (27K–36K) para centralizar a forma em Shape = 5.\]

## Oscilador 3 — placa C (página 27)

Mesma topologia do Osc 2, com estas diferenças:

- **Conversor exponencial com 2N5172 comuns (Q90/Q91), não com o par casado 2C746** \[explica a deriva maior do LFO\]. Não há o trimpot de lei exponencial (PR20) que o Osc 2 tem.
- **Capacitor do integrador C69 = 1 µF** \[contra 15 nF nos Osc 1/2: \~67× maior, daí a faixa 0,025–500 Hz\].
- Somador: PR21 100K (63 Hz com o dial em 8), R244 1K, R245 100K, R246 10K, R247 39K, R249 1K2, R248 68K, R250 120K, C67 1 nF, C68 33 pF, Q92 2N4288, Q93 ME9002, Q94 2N5172, Q95/Q96 BC169C. Entradas: C12 ← VR23 10K lin "Osc 3 Freq"; PB27 (coluna de CV); C11.
- Chave histerética: Q97 ME9002, Q98 2N4288, D46 1N4148, D47 DK10, R251 4K7, R252 10K, R253 8K2, R254 22K, R255 12K, R256 2K7, R257 5K6, R258 8K2.
- Forma: R260 36K, **R261 15K e R262 18K ("WAVEFORM SHAPE ADJUST", selecionados)**, R259 12K, R263 8K2, R264 1K8, Q99/Q100 2N5172, Q101 2N4288, **C70 330 pF** \[o Cloney troca por 1 nF para curar instabilidade em Q99–Q101; o manual de serviço descreve um triângulo "felpudo" com oscilação de \~10 MHz\]. Painel: VR22 10K lin "Osc 3 Shape" (C8).
- Retificador/quadrada: Q102 2N4288, Q103/Q104/Q105 2N5172, R265 2K7, R266 27K, R267 15K, R268 33K, R269 470, R270 2K7, R271 10K, R272 36K, R273 3K9, R274 2K2, R275 8K2, R276 470, R277 2K7.
- **Saídas separadas:** VR21 5K log (quadrada) → **PB5**; VR20 5K log (triângulo) → **PB6** \[o Osc 3 ocupa duas linhas da matriz\].

## Envelope Shaper (trapézio + VCA) — placa B (página 15; desenho "VCS 3/1552/CCT 4")

Blocos: anti-log decay control summer · clamped integrator for attack & decay slope · RC integrator for on & off times · hysteretic switch · linear modulator. Notas a lápis: "Q45 3,5–4,0 \[Vp\], ou >1,5 e ajustar R143"; "2N5172 now BC169C"; "Q48 Vp = 2,5–3,0".

- **Somador antilog do Decay:** PR12 100K (frequência de repique: \~90 % do máximo, \~60–65 Hz), R129 47K, R130 1K, R131 56K, R132 10K, Q38/Q39 2N5172 (par exponencial do decay). Entradas: B31 ← VR8 10K lin "Env Shaper (Decay)" (+12/−9); B27 ← PB28 (coluna de CV do decay).
- **Integrador grampeado (rampas de attack e decay):** Q41/Q42 2N5172, Q40 2N5172, Q43 2N4288, Q44 2N5172, **C46 1 µF 35 V tântalo** \[capacitor de tempo das rampas\], C47 1 nF, R133 2K7, R134 2K7, R135 2K2, R136 47K, R137 15K, R138 470, R139 1K8, R140 470, D25 1N4148. Attack: B28 ← VR10 **1M log** "Env Shaper (Attack)"; lâmpada **L2 24 V 20 mA** \[a lâmpada do painel; o Cloney troca por LED amarelo + zener 6,8 V porque ela vaza o envelope para os VCOs\].
- **Integrador RC dos tempos On e Off:** **C48 2,5 µF 64 V** \[o montador do Synthi A usou 3,3 µF\], Q45 2N5163 (selecionado), R143 1M \[o montador do Synthi A trocou por 750K\], R141 2K7, R142 2K2, R144 8K2, R306 1K, D50/D51 DK10. Painel: VR7 **1M log** (Off), VR9 **1M log** (On). Disparo: S5 "Attack" (botão), entrada SKE5 / "Env Trig" (soquete do teclado).
- **Chave histerética:** Q46 2N5172, Q47 2N4288, D26 1N4148, D27 DK10, R145 8K2, R146 1K, R147 33K, R148 12K \[Cloney: R148 entre 10K e 18K define os tempos On/Off\], R149 8K2, R150 8K2. PR13 100K "THRESHOLD SET".
- **Modulador linear (o VCA do envelope):** **Q48 2N5461 (JFET usado como resistor controlado por tensão)**, Q49 BC169C, Q50 2N4288, D28 DK10, PR7 2M5 "ZERO SIGNAL REJECTION", R151 220, R152 10K, R153 15K, R154 120K, R155 47K, R156 2K7, R157 220, C49 1 nF, C50 16 µF 10 V, C51 16 µF 10 V, C52 330 pF. Entrada de sinal: PB20 → B32. Saída: VR11 5K log "Level (Signal)" → B24 → PB12 (linha 12).
- **Trapézio (saída de controle):** VR12 5K log "Env Shaper (trapezoid)" → PB11 (linha 11). B29, B22, B21, B23 = fiação dos potenciômetros On/Off/Attack.
- &#91;O VCA do envelope é um JFET, não um transcondutor: a distorção e o vazamento (ajustado por PR7/PR13) fazem parte do som e precisam entrar no modelo.\]

## Modulador em anel — placa B (página 19; desenho "VCS 3/1552/CCT 6")

**"Double balanced modulator" a transistores (célula de Gilbert), não um anel de diodos.** O modelo certo é o de Hoffmann-Burchardi (DAFx-09, anel a transistores com assimetrias), que é o que o iVCS3 usa.

- **Entradas:** PB21 → B11 → buffer Q32 2N5172 (R103 10K, R105 6K8, R104 470); PB22 → B13 → buffer Q33 2N5172 (R107 10K, R110 6K8, R109 470). Acoplamento: C42 2,5 µF 64 V + R108 6K8; C44 2,5 µF 64 V + R112 6K8; C41 47 nF + R106 220K; C43 47 nF + R111 220K.
- **Quarteto superior:** IC4 **TAB101** (4 transistores casados, pinos 1–8), R113 47K, R114 33K, R121 2K2, R122 470, R123 470, R124 220.
- **Par inferior:** Q34/Q35 **2C746** (par casado), R115 2K7, R116 2K7, R117 1K, R118 1K, R119 220, fonte de corrente Q36 2N5172 + R120 10K.
- **Ajustes de rejeição:** PR8 100K e PR11 100K (2º harmônico), PR9 100K e PR10 1K (fundamental). Alvo do Cloney: \~60 dB, ≤ 10 mV de vazamento. Especificação: 5 mV p-p (−60 dB) com 1,5 V p-p em uma só entrada.
- **Saída:** Q37 2N4288, R125 27K, R126 1K8, R127 220, R128 1K2, D24 1N4148, C45 16 µF 10 V → B7 → VR6 5K log "Ring Mod. Level" → **PB13** (linha 13).

## Reverb de mola — placa A (página 13)

Blocos: Hi-Zo drive amplifier · pick-up amplifier & voltage controlled mixer. Nota no topo: "all 2N5172 now BC169C".

- **Amplificador de excitação (alta impedância de saída):** entrada PB23 → A28 → C6 → R16 15K / R18 100K; Q8 2N4288; **IC1 MFC6070** (amplificador de potência integrado Motorola, \~1 W); R17 100K, C7 1 nF, C8 10 nF, R311 470K, ZD3 3V6, R312 3K9, R313 10K, C81 470 pF?, R13 47 Ω, R19 47 Ω ¼ W, C10 80 µF 16 V, C9 80 µF 16 V, R21 5K6, R22 68 Ω, C11 2,5 µF 64 V, R20 22K. Saída para a bobina do tanque: A26/A25.
- **Tanque:** "Reverberation unit" com transdutores de entrada (I/P) e saída (O/P) blindados, ligados a A26/A25 e A32/A31. \[Duas molas de 25 e 30 ms segundo as especificações; o montador do Synthi A usou um Accutronics 1BC2D1B e sugere a série 8, de 3 molas.\]
- **Pré do captador:** **Q9 2N5163 (JFET)**, R23 6K8, R24 68K, R25 10K, R26 2K7, C13 10 nF, Q11 2N4288.
- **Mixer controlado por tensão (seco/molhado):** **Q10 2N5163 (JFET como resistor variável)**, C12 16 µF 10 V, C15 16 µF 10 V, R32 220, Q7 2N4288, R14 10K, R27 68K, R28 27K, R29 10K, R30 150K, R31 10K, C14 10 nF, PR3 100K (seco no 0, reverb a partir do 2). Controle: VR5 10K lin "Reverb (Mix)" (+12/−9) → A30; **PB29** = coluna de CV do mix.
- **Saída:** A29/A27 → VR4 5K log "Reverb (Level)" → **PB14** (linha 14).
- &#91;O mix "controlado por tensão" é um JFET, com a não linearidade de um JFET. O manual diz que o amplificador do reverb deve clipar simetricamente e que a saída do tanque varia 10:1 com a frequência.\]

## Canais de saída 1 e 2 — placa A (página 11; versão com 741 e saída a germânio)

Por canal: tone control → control voltage summer → **F.E.T. mod (VCA a JFET)** → amplificador de 1 W. Os dois canais são idênticos; numeração do canal 2 entre parênteses.

- **Entrada e filtro de saída (tone):** PB17 (PB19) → A8 (A14) → R33 10K (R56), Q12 2N5172 (Q16), R34 470 (R57), C16 16 µF 10 V (C24), C18 47 nF (C26), C17 47 nF (C25), R36/R37/R38 2K7 (R59/R60/R61), R35 2K7 (R58). Painel: **VR29 10K lin "o/p filter chnl 1"** (VR28) — um único knob de corte de graves a corte de agudos, plano no centro.
- **Somador de controle e VCA:** R39 220K (R62), Q13 2N4288 (Q17), R40 47K (R63), R41 10K (R64), R42 470K (R65), **Q14 2N5163 (Q18) JFET como atenuador**, D8 1N4148 (D9), PR4 2M5 (PR5) \[vazamento ≤ 5 mV p-p\], R45 3K (R68), R46 15K (R69), C19 16 µF 10 V (C27). Nível: VR33 5K log (VR30) com R302/R303 (R304/R305) 10K/56K e C103 (C104) 10 µF 16 V; **PB31 (PB32) = coluna de CV do nível**.
- **Amplificador de potência:** Q15 (Q19), **741 (A3/A2)** com saída complementar a germânio **AC176K/AC153K** (Q110/Q111, Q112/Q113), R298 (R297) 47 Ω, C81 (C82) 10 pF, R48 (R71) 100K, R47 (R70) 150K, C20 (C28) 1 nF, R49 47 Ω, R50 15 Ω ¼ W, C22 (C30) 100 µF 12 V, C23 100 µF 12 V, R43/R44/R66/R67 1K, R51 8K2, R52–R55 1K, R72 47 Ω ¼ W, R73 15 Ω ¼ W.
- **Pan e saídas:** VR32 (VR31) 1K lin "pan ext" → J8/J7 (saídas de sinal); alto-falantes internos LS1/LS2 25 Ω com chaves S1/S2; fone estéreo J10; R309/R310 18K + C107/C108 1 µF → **PB1 / PB2** \[as linhas 1 e 2 da matriz recebem a saída de cada canal, o que permite realimentação\].
- **Disparo do envelope pelo jack do fone:** D52 3V6, D49 1N4148, R314 100K ("Env Trig — see circ 4").

## Amplificadores de entrada 1 e 2 — placa B (página 21)

"Hi gain Mic/operational amplifier" discreto, idêntico nos dois canais (canal 2 entre parênteses).

- Par diferencial Q51/Q52 BC169C (Q54/Q55), Q53 2N4288 (Q56), R160 100K (R166), R161 15K (R167), C53 10 nF (C55), R162 2K7 (R168), R163 220 Ω (R169).
- **Realimentação R159 100K (R165).** Microfone pelo resistor de 470 Ω R158 (R164) → **ganho ≈ 213 (×200)**; linha (High level, J3/J4) por R307 47K (R308) → **ganho ≈ 2,1 (×2)** \[bate com Hinton e com a especificação\]. Microfone 600 Ω acoplado por C105 2,5 µF 64 V (C106). Entrada DC do teclado: SKE1 (SKE6) e SKE3 do soquete Jones.
- **Saída:** B1 (B4) → VR25 5K log "i/p level chnl 1" (VR24) → **PB8 / PB9** (linhas 8 e 9).

## Gerador de ruído e medidor — placa C (página 29; "VCS 3/1553/CCT 11")

- **Fonte de ruído:** junção de transistor **Q106 2N5172 "select"** \[selecionado no teste; 2N5172 da CDIL não geram ruído e os da Fairchild sim; leva 20–30 s para começar\]. Amplificação: Q107 2N5172, Q108 2N4288, R278 47K, R279 2K7, R280 470K, C71 16 µF 10 V, **PR22 10K (nível: \~3 V p-p)**, R283 330, R284 1K, Q109 2N5172, R281 1K, R282 1K, C76 100 µF 12 V.
- **Rede de tom (Colour):** C72 330 pF, R285/R286/R287 2K7, C73 47 nF, C74 47 nF, C75 100 µF 12 V, C77 100 µF 12 V; **VR27 10K lin "Noise Gen. (Colour)"** \[rede passiva de inclinação grave↔agudo\]. Saída: VR26 5K log "Noise Gen. (Level)" → **PB7**.
- **Medidor:** seguidor DC Q57 BC169C + Q58 2N4288, R170 470K, R171 120K, R172 2K7, R173 1K8, D31 1N4148; retificador C56 16 µF 10 V, D29 DK10, R174 18K, R175 470, **PR14 10K (zero)**; M1 1 mA fundo de escala; chave S3 "sig. levels / cont. volts". Entrada **PB18** (coluna B), também ligada ao jack **Scope J9**. \[O Cloney avisa que R173 e R174 vêm trocados em algumas unidades e que a serigrafia "METER ADJ" está em PR22, que na verdade ajusta o ruído.\]

## Mapa da matriz (números de patchboard)

**PB1–PB16 são as linhas (fontes) e PB17–PB32 são as colunas A–P (destinos).**

| Linha | Fonte | Coluna | Destino |
| --- | --- | --- | --- |
| 1 | Saída canal 1 (realimentação) | A (PB17) | Entrada do canal de saída 1 |
| 2 | Saída canal 2 | B (PB18) | Medidor / Scope |
| 3 | Osc 1 (senoide + rampa somadas) | C (PB19) | Entrada do canal de saída 2 |
| 4 | Osc 2 (quadrada + triângulo somados) | D (PB20) | Entrada de sinal do envelope (VCA) |
| 5 | Osc 3 quadrada | E (PB21) | Modulador em anel, entrada A |
| 6 | Osc 3 triângulo | F (PB22) | Modulador em anel, entrada B |
| 7 | Ruído | G (PB23) | Entrada do reverb |
| 8 | Amplificador de entrada 1 | H (PB24) | Entrada de sinal do filtro |
| 9 | Amplificador de entrada 2 | I (PB25) | CV de frequência do Osc 1 |
| 10 | Filtro/oscilador | J (PB26) | CV de frequência do Osc 2 |
| 11 | Trapézio (CV do envelope) | K (PB27) | CV de frequência do Osc 3 |
| 12 | Sinal do envelope (saída do VCA) | L (PB28) | CV do Decay |
| 13 | Modulador em anel | M (PB29) | CV do Mix do reverb |
| 14 | Reverb | N (PB30) | CV de frequência do filtro |
| 15 | Joystick (eixo 1) | O (PB31) | CV de nível do canal 1 |
| 16 | Joystick (eixo 2) | P (PB32) | CV de nível do canal 2 |

**Confirmado para o Synthi A:** a foto da matriz na pasta (`1SrTmnP8…jpg`, 3101×3359) mostra exatamente estas legendas nas colunas e nas linhas.

**A confirmar para o VCS3 Mk1:** o manual do VCS3 diz que o jack SCOPE está na fileira A e as saídas de controle nas fileiras B e C. O redesenho de Graham Hinton dos amplificadores de saída ("used on VCS3 Mk I and Synthi A Mk I only") põe "Control Output Ch1" junto de PB18 e "Control Output Ch2" junto de PB19. Conclusão provisória: no VCS3 Mk1 as colunas A e B trocam de função (A = scope/medidor, B = canal 1). Falta uma foto nítida da serigrafia da matriz de um VCS3 Mk1.

## Fonte de alimentação — placa A (páginas 8 e 9)

- **Versão "a" (página 8, "A board PSU cct 12/01 version a"):** ponte retificadora, C101 1000 µF 50 V, C102 2400 µF 35 V, R301 15 Ω 5 W; reguladores discretos para **+12 V** (Q2 2N4288, Q3 2N5172, Q4 BFY51, D5, PR1 10K) e **−9 V** (Q5 2N4288, Q6 2N5172, Q7 BFY51, PR2 10K); Q1 BFY51 + R9 15 Ω 2,5 W geram **+11 V para os amplificadores de potência e o reverb**.
- **Versão Synthi A (página 9, PCB 33/44):** reguladores com amplificadores operacionais A1/A2, transistores de passagem **TIP3055** (×2) e BFY51 (×2), limitação de corrente (R1 0,33 Ω, R9 0,47 Ω), zener ZD2 5V1, R3 2K7 2%, R4 1K5 2%, R5 10K 2%, R6 7K5 2%, **PR2 1K (+12 V)** e **PR1 1K (−9 V)**, C4 2000 µF 25 V, C5 1000 µF 25 V. \[É a fonte mais robusta do Mk2/AKS, capaz de alimentar o KS.\]
- &#91;Para o plugin, a fonte importa por dois efeitos: os trilhos **+12 V / −9 V** definem onde cada estágio satura; o hum de 100 Hz é defeito, não característica.\]

## KS — teclado de toque e sequenciador (páginas 35–56)

Descrição bloco a bloco no manual de serviço (texto datilografado, OCR ruim, lido por amostragem):

- **Varredura do teclado:** oscilador de endereço (Schmitt E28) gera um código de 4 bits que percorre multiplexadores de 16 entradas (E15, E27 para o teclado; outro para os pads de transposição). São **30 notas**, então duas entradas ficam livres. A nota tocada fica numa memória curta de flip-flops tipo D (E16–E18).
- **Conversão:** **DAC de 5 bits** discreto (Q1–Q5) para a nota; um segundo DAC para a memória e outro para o medidor (posição na sequência).
- **Memória:** **palavra de 6 bits × 256 posições** em registradores de deslocamento MOS (MF50052T ou MF71CA): 5 bits para a nota e 1 bit para o disparo do envelope.
- **Gravação e reprodução:** pads RECORD e PLAY; relógio ajustável; posições vazias são puladas por um gerador de "skip" de alta velocidade \[daí o pequeno silêncio no fim do loop\].
- **Função aleatória:** pad RANDOM que usa o relógio de endereço para escolher notas ao acaso.
- **Função dinâmica:** tensão de "dynamic" gerada pelo toque, com decaimento por capacitor.
- **Pads de transposição:** transpõem a sequência em reprodução.
- Esquemas desenhados: páginas 52–56 deste PDF, o redesenho de Hinton (`ks.gif`) e o PDF de 88 páginas `ems-synthi-aks-circuit-diagrams-and-service-manual.pdf` (EMS of America, Williamsburg), que é **só do KS** (16 esquemas).
- &#91;Para o plugin, o KS se modela como lógica digital exata: 256 passos × (nota 5 bits + gatilho), relógio variável, skip, random, transposição, dinâmica.\]

## Teclado DK1/DK2 (páginas 57–59)

Amplificador do teclado dinâmico (CA3046, presets PR1–PR5) e procedimento de ajuste. Só interessa se o DK1 for emulado como acessório do VCS3; não transcrevi componente a componente.

## Outros esquemas da pasta

- `EMS-VCS3-schema.pdf`: digitalização da Yusynth dos mesmos 10 desenhos. Só o Osc 1 está em alta resolução; serve para conferência.
- `vcs3out.gif`, `vcs3psu.gif`, `ks.gif`: redesenhos de Graham Hinton (saídas do Mk1, fonte, KS).
- `diode-VCF-sch.gif`: **não é o esquema da EMS**; é um filtro de escada de diodos de DIY com CA3046 e ±15 V. Não usar como referência de valores.
- `PA234a/b.gif`: folha de dados do GE PA234 (amplificador de 1 W). `TAB101.pdf`: folha de dados do quarteto casado do modulador em anel.
