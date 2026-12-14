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

## Correção de infraestrutura

Desde a etapa 1 o CI chamava `ctest` sem que os testes estivessem registrados na raiz do projeto, então a etapa "Test" passava **sem rodar nenhum teste**. Os 16 alvos da etapa 2 que você viu em `medicoes.md` vinham da ferramenta de medições, não do Catch2. Corrigido na etapa 3 (`enable_testing` na raiz e `--no-tests=error`); com os testes realmente rodando, todos passam.

## Escuta da etapa 2 (Pedro, 13/12, Live no Mac)

Tudo conferido: sidechain → matriz → saída, filtro de tom (sentido aprovado), pan, nível 0 em silêncio, saturação, CV de nível pelo joystick, medidor, estado salvo e restaurado.
