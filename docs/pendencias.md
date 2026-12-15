# Pendências

O que ficou fora do esperado, ou foi suposto sem documento, com o motivo. Atualizado a cada etapa.

## Etapa 2 — matriz, canais de saída, entradas, joystick, medidor

| Item | O que fiz | Por quê / o que falta |
|---|---|---|
| Layout da matriz do VCS3 Mk2 | Uso o layout do Synthi (deduzido) | Nenhuma foto de matriz de VCS3 Mk2 confirma. O mapa é uma tabela em `engine/src/matrix.cpp` |
| Valor do pino verde | 9,24 kΩ (dá 0,66 × a transferência do pino branco, como o iVCS3) | Não documentado. Se aparecer o valor real, troca-se uma constante |
| Impedância de saída dos módulos | 300 Ω + potenciômetro de nível de 5 kΩ log (300 Ω a ~1,55 kΩ) | Os 300 Ω e a curva log são suposição. Seu texto fala em 300 Ω–3 kΩ. Confiro módulo a módulo quando cada esquema for revisto |
| Impedância das colunas | 10 kΩ em todas | O canal de saída (R33 10K) confere com o esquema. O medidor e as colunas de CV não foram conferidos no esquema |
| Lei do nível do canal de saída (JFET Q14/Q18) | Curva calibrada aos pontos de fábrica e a 15 dB/V | A topologia do estágio do JFET não ficou legível no scan. Falta modelar a distorção do JFET; hoje o estágio é limpo até o ceifamento do amplificador |
| Sentido do filtro de tom | 0 = corta agudos, 10 = corta graves | Não achei no manual qual lado é qual |
| Ceifamento do amplificador de saída | ±7 V suave | Deduzido do fone (10 Vpp em 50 Ω com resistor em série). O esquema não dá o valor |
| Canais de saída acoplados em AC | Sim (C16, C19, C107) | O Handbook diz "±5 V DC" nas saídas de controle. Isso deve valer para uma versão posterior do Synthi; o esquema do VCS3 que temos tem capacitores em série. Consequência: o canal de saída não serve como VCA de CV lenta |
| Entrada de microfone | Ganho 213 (R159/R158 do esquema) | **Decidido pelo Pedro (13/12): manter ×213.** O "×100 / 50 mV → 5 Vpp" do prompt não tem fonte |
| Polaridade das entradas | Inversoras | Documentado: `13c5a8.pdf` p.20 ("Inverting operational amplifier"); o Handbook usa isso para gerar CV invertida |
| Balística do medidor | 2ª ordem, 1,5 Hz | Suposição (galvanômetro típico) |
| Modo "matriz com buffer" | Não feito | Opcional no plano; fica para depois |
| pluginval no CI | Não feito | Entra numa etapa seguinte |

## Etapa 3 — osciladores 1–3 e ruído

| Item | O que fiz | Por quê / o que falta |
|---|---|---|
| Método de modelagem | Acumulador de fase com taxa `f = f_ref · 2^(dial·1,5 + CV/sensibilidade)`, bordas com PolyBLEP/PolyBLAMP, a 4× | Integrador + chave histerética se comportam como oscilador de relaxação ideal nessas taxas. **Não modelei** o conversor exponencial com o par 2C746 (curvatura do V/oit, deriva térmica) nem a histerese real da chave: aparecem só como tolerância de calibração. Fica para a etapa 9 se a escuta pedir |
| Lei do dial | Exatamente 1,5 oitava por divisão | A fábrica admite ±2 % por divisão e o pote real não é perfeitamente exponencial. Com tolerância ligada: ±1 % na inclinação |
| Calibração | Dial 6 = 261 Hz (Osc 1/2) e dial 8 = 63 Hz (Osc 3) | Os valores de 2093 Hz (manual) e 261,6 Hz (tabela) foram descartados a favor da fábrica (2088 / 261) |
| Formas do Osc 2/3 | Shape 0 = rampa subindo e pulso de largura 0; 5 = triângulo e 50 %; 10 = rampa descendo e largura 100 % | Lido do desenho da fábrica (`EMS SM.pdf` p.26). O sentido (qual extremo é rampa subindo) é leitura do desenho |
| Assimetria em torno de 0 V (Osc 2/3) | Pulso entre −Vpp/2 e +Vpp/2, centrado no meio; a assimetria vem da largura do pulso. Com tolerância: nível DC de até ±0,15 V | O `EMS SM.pdf` diz "não simétricas em relação a 0 V" mas **não dá os níveis DC**. O circuito (deslocador DC e retificador) não foi resolvido no scan. **Pergunta aberta:** se você tiver uma foto de osciloscópio, isso muda o efeito do Osc 2/3 como CV |
| Faixa do Shape do Osc 1 | Shape 0..10 gira a fração de descida do triângulo de 10 % a 90 %; 5 = seno limpo | Faixa suposta. O formador triângulo→seno é uma curva `sin` ideal (THD 0,2 %); o de diodos real tem espículas no pico |
| Níveis | Osc 1: seno e rampa 1,5 Vpp; Osc 2: pulso 2 Vpp, rampa 3,5 Vpp; Osc 3: quadrada 5 Vpp, triângulo 6 Vpp | Fábrica. Medidos no nó da linha com o outro potenciômetro de nível em 0 |
| Resistores em série das saídas | Osc 1: R292 3K3 (rampa) e R293 2K7 (seno); Osc 2: 2K7 e 2K7; Osc 3 e ruído: sem série | A atribuição 3K3 = rampa é suposição. Cada potenciômetro de nível carrega o outro ramo (por isso "desligue a onda que você não quer") |
| Vazamento do Osc 3 no Osc 2 | Parâmetro `osc3_leak` (0 = sem defeito): FM de até ±0,02 oitava com o triângulo do Osc 3 | **Magnitude inventada**: o manual só diz que existe e depende do Shape do Osc 3. Não depende do Shape no meu modelo |
| Ruído | Gaussiano; 3 Vpp lidos como ±3σ numa banda suposta de 100 kHz; Colour como divisor passa-baixa/passa-alta em 1,25 kHz | Banda do ruído real, curva real do Colour e o espectro do diodo selecionado não são documentados. O diodo "leva 20–30 s para começar" não foi modelado |
| Tolerância dos osciladores | Rastreio Osc 1 × 2: ±0,03 % na sensibilidade; Osc 3: ±3 %; amplitudes ±5 % | Escolhidos para passar na especificação de 3 batimentos/s. O Osc 3 (2N5172 comuns, sem par casado) deve ter mais deriva, mas o valor é suposição |
| CPU | Não medida | Entra quando houver filtro e reverb (etapas 4–5) |

## Joystick: tensão de deflexão (decidido em 13/12)

| Item | O que fiz | Por quê / o que falta |
|---|---|---|
| Deflexão | Mudei de ±2 V para **±1,5 V** | A tabela de especificações do manual de serviço (`13c5a8.pdf` p.7, "Joystick: Voltage Output 2 x ±1.5V dc") confirma o Handbook. O ±2 V vinha da SOS e dos manuais do VCS3/Synthi. O PDF não traz esquema do joystick, só essa tabela |
| Medido antes da troca (±2 V, VCS3 e AKS, eixos X e Y) | −0,25 → 90,6 Hz; 0,25 → 751,9 Hz; 0,5 → 2166 Hz (Osc 1 em 261 Hz) | ≈6,1 oit/unidade (≈1,95 V, perda de ~2 % na matriz). Com X ou Y = 1,0 o pico fica perto de 18 kHz e o Tuner lê um subharmônico (5996 Hz) |
| Esperado com ±1,5 V | −0,25 → ~119 Hz; 0,25 → ~570 Hz; 0,5 → ~1250 Hz; 1,0 → ~6 kHz (4,6 oit) | **Confirmado na escuta (13/12, VCS3 e AKS, eixos X e Y):** −0,25 → 118,0 Hz; 0,25 → 577,1 Hz; 0,5 → 1276 Hz; 1,0 → 6231 Hz (leitura verdadeira). Bate com 1,5 V menos ~2 % da matriz |

## Etapa 4: filtro e modulador em anel (13/12)

**Fontes lidas:** Civolani & Fontana (DAFx-08, as duas cópias em `docs/fontes/`), o guia do Zambon & Fontana (DAFx-11), o artigo do iVCS3 (Giordani & Petrolati) e os esquemas `13c5a8.pdf` p.17 (filtro, "VCS 3/1553/CCT 5") e p.19 (anel, "CCT 6"), com o texto de ajuste das p.18 e p.20. O `DAFx11_RingMod.pdf` (Parker) trata de anel **de diodos**. O esquema mostra que o anel da EMS é **a transistor** (IC4 TAB101 sobre o par Q34/Q35), então esse artigo não se aplica.

**Conferência do esquema contra o artigo:** a escada da EMS tem 4 capacitores de **0,1 µF** (C33–C36). A Fig. 1 do artigo mostra 10 nF, mas é um desenho redesenhado para o PSpice. O guia do Zambon diz C = 0,1 µF. Isso não muda nada no plugin, porque a corrente I0 é calibrada pelo alvo de fábrica (261 Hz).

| Item | Decisão | Por quê / status |
|---|---|---|
| Modelo do filtro | Equações (30) de Civolani & Fontana: escada de diodos com 4 estados e tanh, integrada pela regra trapezoidal com Newton-Raphson (3 a 5 iterações por amostra) | Mesma regra do Zambon & Fontana. Roda a 4× (192 kHz). O 8× não pareceu necessário, mas falta medir o aliasing |
| Response | Ganho de realimentação `kf = 0,5 + 4,85 × Response/5` | No modelo linearizado, o filtro começa a oscilar em kf = 5,35, então isso dá início exato em Response 5 ("oscila só acima de 5", EMS SM p.16). Em 10, kf ≈ 10, como no artigo ("ganho até ~10"). O JFET Q26 real não foi modelado: com a tolerância, o início varia ±5 % |
| Calibração | I0 = 33,15 µA no F 5 dá 261 Hz em Response 10; ganho de saída para 1,5 Vpp nessa condição | Alvos de fábrica (p.16). A forma sai com THD ≈ 1,5 % ("razoavelmente senoidal") |
| Entrada | Divisor R84 8K2 / R85 2K2 (×0,21) até o par diferencial | Do esquema. **Verificação independente:** com esse divisor e a calibração acima, o ganho na banda passante em Response 0 sai ≈ 1,0 sem nenhum ajuste |
| Saída | Saída = kf·v4 (a saída do amplificador de realimentação do artigo) | Não consegui ler no scan se a EMS tira a saída antes ou depois da realimentação. Com esta escolha o ganho na banda passante fica perto de 1 em qualquer Response. A outra leitura derrubaria os graves em até 35 dB com Response alto |
| Faixa do botão Frequency | 1,1 oitava por divisão: F 0 ≈ 6–8 Hz, F 10 ≈ 11,6 kHz | **Suposição.** O manual diz "cerca de 10 Hz a 12 kHz" e a tabela diz 5 Hz–10 kHz. A conta pelo esquema (VR3, R75, R76, R77) daria ~1,3 oit/div, mas depende de onde R77 se liga, que não li com certeza |
| CV | 0,2 V/oit incluindo o pino de 2k7 | SOS e Handbook |
| "Slew" do CV | Passa-baixa de 8,9 ms (C31 10 µF com ~0,9 kΩ no nó do exponencial), **ligado por padrão**; parâmetro "Filter CV slew (original)" para desligar | **Suposição** sobre o valor: o resistor equivalente depende de R77 |
| Acoplamento da realimentação | Passa-altas de 2 Hz | Valor do artigo (C7/R7); o da EMS não foi lido |
| Filtro pós-1974 (5º polo) | **Fora desta etapa** | Opção futura |
| Modelo do anel | Célula de Gilbert: `G·tanh(sA·a)/sA · tanh(sB·b)/sB` mais vazamento | A entrada A vai ao quad (chaveia mais), a B ao par com resistores de emissor de 1K (quase linear) |
| Nível do anel | G = 4/V: 1,5 Vpp nas duas entradas dão ~1,75 Vpp em 2f; saída limitada em 6 Vpp | **Suposição.** O manual só diz "pelo menos do tamanho da entrada" e "saída 6 Vpp" |
| Vazamento do anel | Nominal: 3,5 mVpp de fundamental + 1,5 mVpp de 2º harmônico com 1,5 Vpp (≈ 5 mVpp típico); com tolerância, até 1,9× (< 10 mVpp) | Decisão já registrada (vazamento em volts). A deriva térmica da entrada A não foi modelada |
| Acoplamento das entradas do anel | Passa-altas de 9,4 Hz (C42/C44 2,5 µF com ~6k8) | **Suposição** sobre a carga |

**Escuta (Pedro, 14–15/12, VCS3 e AKS):** confirmada. Filtro: auto-oscilação em 261 Hz, varredura F 0–10, limiar perto de Response 5, filtragem e slew como esperado. Anel: 522,0 Hz no Tuner (seno × triângulo, Osc 1 e 2 no dial 6); sem a entrada B, ~57 dB de rejeição (pico de ~-15 dB para ~-72 dB). Não medidos ainda: aliasing do filtro e CPU.

## Etapa 5: envelope e reverb de mola (15/12)

**Fontes lidas:** esquemas `13c5a8.pdf` p.15 (envelope, "VCS 3/1552/CCT 4") e p.13 (reverb), texto de ajuste p.14 do EMS SM (envelope) e p.13 (reverb), o artigo do iVCS3 (Giordani & Petrolati, seções 6 e 8: re-disparo a partir da tensão atual, mola com allpass dispersivo, tabela de 11 pontos do botão Decay medida num VCS3 de 1969) e a transcrição em `pesquisa-base.md`. Os esquemas escaneados são ilegíveis nos valores pequenos, então nenhum componente foi tirado deles além dos já transcritos.

| Item | Decisão | Por quê / status |
|---|---|---|
| Fases do envelope | Off → Attack → On → Decay → Off. Apertar o botão sempre vai para o ataque **a partir da tensão atual**; segura em cheio enquanto apertado; só depois contam o On e o Decay | iVCS3, figs. 10–12 |
| Trapézio | +3 V desligado, −3 V ligado (polaridade invertida é característica do original) | Decisão anterior (±3 V), manual do VCS3. Uma opção "polaridade normal" pode vir depois |
| Attack | 2 ms a 1 s, exponencial pelo botão (2 ms × 500^(botão/10)) | Handbook. **Curva do botão suposta**: o pot é 1M log, mas a curva real não foi medida |
| On | 5 s × curva logarítmica do botão quando apertado uma vez (mínimo 4 s); **2,5 s** quando recicla sozinho (fator 0,5) | EMS SM p.14: "~5 s, mínimo absoluto 4 s" e "tempo On é sempre menor quando recicla sozinho" |
| Decay | Tabela de 11 pontos do iVCS3 (0,010 … 11 s) com interpolação linear; **ponto 0 = 3,4 ms** (calibra o trapézio livre em ~65 Hz, ajuste PR12) e **ponto 10 = 20 s** ("deve passar de 15 s"). O CV multiplica o tempo por 2^(V/0,4 V) | Tabela do iVCS3 + texto de ajuste. O sinal do CV (positivo = mais lento) é **suposição** |
| Off | Carga RC do C48 efetivo (9,8 µF) pelo pot de 1M log em direção à alimentação, com carga de 100K; recicla enquanto o RC chega ao limiar Vp de Q45 (3,75 V, ±0,25 V). Dá 10 ms em 0, ~0,5 s em 5, infinito a partir de ~6,6 | EMS SM p.14: "não recicla com Off em 10, confira com 7". **Os valores do RC são calibrados**, não lidos (R148 e Vp entram só como tolerância). Com tolerância 100 % nenhuma unidade recicla em 7 |
| Modulador (VCA) | Ganho 1,6 (coluna → linha) × posição do trapézio, vazamento de 3·10⁻⁴ ("rejeição de sinal zero" após PR7), curvatura de JFET de 0,04/V só no meio da faixa, limite de ±3 V (5 Vpp) | Alvos: vazamento ≤ 5 mVpp, saída ≥ entrada com Attack apertado. **A curvatura é suposição** |
| Reverb: estrutura | Duas molas de 25 e 30 ms em laço, cada uma com 24 allpass de 1ª ordem (a = −0,55), perda passa-baixas de 3,5 kHz e realimentação 0,90; tanque a ~24 kHz, filtro de entrada e saída em 7 kHz | Parker / iVCS3. **Densidade, brilho e decaimento foram ajustados na conta, não por medição**: não há resposta ao impulso do tanque original |
| Reverb: Mix | Seco em 0 e 2; a mistura sobe linear de 2 a 10 (0 % a 100 %); o CV soma de −2 V (0 %) a +2 V (100 %). Em 10 sai **só o molhado** | Texto de ajuste (PR3) e Handbook. **A curva do JFET Q10 foi tomada como linear** |
| Reverb: amplificador | Ceifa simétrica suave em ±3 V na entrada do tanque e na saída | EMS SM p.13: "o amplificador do reverb deve ceifar simetricamente" |
| Decaimento do reverb | ~1,6 s a −60 dB com Mix 10 | SOS (~2 s). Ajuste de escuta |
| Parâmetros novos | Envelope attack/on/decay/off, Envelope signal level (linha 12), Envelope trapezoid level (linha 11), Envelope attack (botão), Reverb mix, Reverb level (linha 14) | O botão Attack é um parâmetro de liga/desliga; o gatilho pelo teclado/MIDI fica para a etapa 6 (`Engine::setExternalGate`) |

## Correção de infraestrutura

Desde a etapa 1 o CI chamava `ctest` sem que os testes estivessem registrados na raiz do projeto, então a etapa "Test" passava **sem rodar nenhum teste**. Os 16 alvos da etapa 2 que você viu em `medicoes.md` vinham da ferramenta de medições, não do Catch2. Corrigido na etapa 3 (`enable_testing` na raiz e `--no-tests=error`); com os testes realmente rodando, todos passam.

## Escuta da etapa 2 (Pedro, 13/12, Live no Mac)

Tudo conferido: sidechain → matriz → saída, filtro de tom (sentido aprovado), pan, nível 0 em silêncio, saturação, CV de nível pelo joystick, medidor, estado salvo e restaurado.
