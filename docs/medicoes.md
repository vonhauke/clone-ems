# Medições — alvos de fábrica × plugin

Gerado por `tools/medicoes` (motor 0.1.0). Não editar à mão: o CI regenera este arquivo.

| Bloco | Medição | Alvo | Fonte do alvo | Medido | Passou |
|---|---|---|---|---|---|
| Saídas | Nível 5, rampa do Osc 1 nos dois canais (saída esquerda) | ~1 Vpp | EMS SM.pdf, Output Channels | 0.999 Vpp | sim |
| Saídas | Nível 5 (saída direita) | ~1 Vpp | EMS SM.pdf, Output Channels | 0.999 Vpp | sim |
| Saídas | Vazamento com nível 0 | ≤ 5 mVpp | EMS SM.pdf, Output Channels | 2.39 mVpp | sim |
| Saídas | Diferença entre canais, nível 4 (pior de 20 unidades, tolerância 100 %) | dentro de 20 % | EMS SM.pdf, Output Channels | -9 % | sim |
| Saídas | Diferença entre canais, nível 5 (pior de 20 unidades, tolerância 100 %) | dentro de 20 % | EMS SM.pdf, Output Channels | -9 % | sim |
| Saídas | Diferença entre canais, nível 6 (pior de 20 unidades, tolerância 100 %) | dentro de 20 % | EMS SM.pdf, Output Channels | -6.77 % | sim |
| Saídas | Máximo antes de ceifar (THD < 1 %), nível 6, dois canais | ≥ 2,5 Vpp | EMS SM.pdf, Output Channels | 4.24 Vpp | sim |
| Saídas | Filtro de tom em 0, 5 kHz (relativo ao centro) | corta agudos | 13c5a8.pdf p.11 | -12.3 dB | sim |
| Saídas | Filtro de tom em 10, 100 Hz (relativo ao centro) | corta graves | 13c5a8.pdf p.11 | -22 dB | sim |
| Saídas | CV de nível (+1 V no joystick, nível 3) | 15 dB/V (média) | Handbook p.15 | 14.7 dB | sim |
| Entradas | Linha: 2 Vpp na entrada | 4 Vpp | prompt, parte 3 (ganho ×2,13 do esquema) | 4.26 Vpp | sim |
| Entradas | Microfone: 5 mVpp na entrada | ganho ≈ 213 (esquema) | 13c5a8.pdf p.21 | 1.06 Vpp | sim |
| Joystick | Deflexão total, Range 10 | 1,5 V (manual de serviço e Handbook) | 13c5a8.pdf p.7 | 1.5 V | sim |
| Medidor | Modo controle, +1 V na fonte | fundo de escala (+1) | Handbook p.15 | 1  | sim |
| Medidor | Modo controle, -0,5 V na fonte | -0,5 (zero no centro) | Handbook p.15 | -0.5  | sim |
| Medidor | Modo sinal, seno de 4 Vpp | fundo de escala (1) | Handbook p.15 | 1  | sim |
| Osc 1 | Dial 6 | 261 Hz | EMS SM.pdf, Oscillator 1 (p.22) | 261 Hz | sim |
| Osc 1 | Dial 8 | 2088 Hz (fábrica: ±1 divisão; aqui ±3 %) | EMS SM.pdf, Oscillator 1 (p.22) | 2.09e+03 Hz | sim |
| Osc 1 | Seno, Shape 5 | ≈ 1,5 Vpp | EMS SM.pdf, Oscillator 1 (p.22) | 1.5 Vpp | sim |
| Osc 1 | Rampa | ≈ 1,5 Vpp | EMS SM.pdf, Oscillator 1 (p.22) | 1.5 Vpp | sim |
| Osc 1 | Seno limpo com Shape em 5 (THD) | senoidal | EMS SM.pdf, Oscillator 1 (p.22) | 0.213 % | sim |
| Osc 1 | Shape em 10 distorce o seno (THD) | Shape altera a forma | EMS SM.pdf, Oscillator 1 (p.22) | 48.1 % | sim |
| Osc 2 | Dial 6 | 261 Hz | EMS SM.pdf, Oscillator 2 (p.24) | 261 Hz | sim |
| Osc 2 | Dial 8 | ≈ 2088 Hz | EMS SM.pdf, Oscillator 2 (p.24) | 2.09e+03 Hz | sim |
| Osc 2 | Dial 10 | ≥ 10 kHz | EMS SM.pdf, Oscillator 2 (p.24) | 1.67e+04 Hz | sim |
| Osc 2 | Pulso | 2 Vpp | EMS SM.pdf, Oscillator 2 (p.24) | 2 Vpp | sim |
| Osc 2 | Rampa/triângulo | 3,5 V | EMS SM.pdf, Oscillator 2 (p.24) | 3.5 Vpp | sim |
| Osc 1 × Osc 2 | Rastreio de 261 Hz a ~2 kHz (pior de 20 unidades, tolerância 100 %) | ≤ 3 batimentos/s | EMS SM.pdf, Oscillator 2 (p.24) | 2.52 Hz | sim |
| Osc 3 | Dial 8 | 63 Hz | EMS SM.pdf, Oscillator 3 (p.26) | 63 Hz | sim |
| Osc 3 | Dial 10 | 500 Hz | EMS SM.pdf, Oscillator 3 (p.26) | 504 Hz | sim |
| Osc 3 | Dial 0: período | > 20 s | EMS SM.pdf, Oscillator 3 (p.26) | 65 s | sim |
| Osc 3 | Triângulo, Shape 5 | ~5–6 Vpp (6 Vpp no desenho) | EMS SM.pdf, Oscillator 3 (p.26) | 6 Vpp | sim |
| Osc 3 | Quadrada, Shape 5 | ~5 Vpp | EMS SM.pdf, Oscillator 3 (p.26) | 5 Vpp | sim |
| Osc 3 | Quadrada em Shape 5: largura | 50 % | EMS SM.pdf, Oscillator 3 (p.26) | 49.6 % | sim |
| Osc 3 | Quadrada em Shape 0: largura (rampa) | ≈ 0 % | EMS SM.pdf, Oscillator 3 (p.26) | 0.992 % | sim |
| Osc 3 | Quadrada em Shape 10: largura (rampa) | ≈ 100 % | EMS SM.pdf, Oscillator 3 (p.26) | 99 % | sim |
| Ruído | Colour 5, nível máximo | ≈ 3 Vpp | EMS SM.pdf, Noise (p.28) | 2.84 Vpp | sim |
| Ruído | Colour 5: inclinação agudo − grave | branco (plano) | 13c5a8.pdf p.29 | 0.125 dB | sim |
| Ruído | Colour 0: inclinação agudo − grave | grave (vermelho) | 13c5a8.pdf p.29 | -19 dB | sim |
| Ruído | Colour 10: inclinação agudo − grave | agudo (azul) | 13c5a8.pdf p.29 | 13.4 dB | sim |
| Matriz × Osc | Rampa do Osc 1 em nível máximo → saída 1 (nível 5) | ~1 Vpp | EMS SM.pdf, Output Channels | 0.997 Vpp | sim |
| Matriz × Osc | Sensibilidade do Osc 1 por um pino de 2k7 | 0,32 V/oit → 3,1 oit/V | UserManual p.5 | 3.05 oit/V | sim |
| Filtro | Response 10, F 5, nível máximo: oscilação | ≈ 1,5 Vpp | EMS SM.pdf p.16 (Filter/Oscillator) | 1.5 Vpp | sim |
| Filtro | Response 10, F 5: frequência | 261 Hz (PR6) | EMS SM.pdf p.16 (Filter/Oscillator) | 261 Hz | sim |
| Filtro | Response 10, F 5: forma (THD) | razoavelmente senoidal | EMS SM.pdf p.16 (Filter/Oscillator) | 1.68 % | sim |
| Filtro | Início da oscilação (Response), F 3 | só acima de 5 | EMS SM.pdf p.16 (Filter/Oscillator) | 5.29  | sim |
| Filtro | Início da oscilação (Response), F 5 | só acima de 5 | EMS SM.pdf p.16 (Filter/Oscillator) | 5.04  | sim |
| Filtro | Início da oscilação (Response), F 8 | só acima de 5 | EMS SM.pdf p.16 (Filter/Oscillator) | 5  | sim |
| Filtro | Faixa: F 0, Response 10 | ~10 Hz (tabela: 5 Hz) | EMS SM.pdf p.16 (Filter/Oscillator) | 7.31 Hz | sim |
| Filtro | Faixa: F 10, Response 10 | ~12 kHz (tabela: 10 kHz) | EMS SM.pdf p.16 (Filter/Oscillator) | 1.16e+04 Hz | sim |
| Filtro | Ruído na saída com Response abaixo da oscilação (4) | < 5 mVpp | EMS SM.pdf p.16 (Filter/Oscillator) | 0.00378 mVpp | sim |
| Filtro | Sensibilidade por um pino de 2k7 | 0,2 V/oit → 4,9 oit/V | SOS; Handbook | 4.88 oit/V | sim |
| Anel | Mesmo seno de 1,5 Vpp nas duas entradas: saída | ≥ a entrada (1,5 Vpp) | EMS SM.pdf p.18 (Ring Modulator) | 1.79 Vpp | sim |
| Anel | Mesmo seno nas duas entradas: 2f acima de f | dobro da frequência | EMS SM.pdf p.18 (Ring Modulator) | 50.3 dB | sim |
| Anel | Vazamento, 1,5 Vpp só na entrada A | ≤ 10 mVpp (típico 5) | EMS SM.pdf p.18 (Ring Modulator) | 3.79 mVpp | sim |
| Anel | Vazamento, 1,5 Vpp só na entrada B | ≤ 10 mVpp (típico 5) | EMS SM.pdf p.18 (Ring Modulator) | 3.79 mVpp | sim |
| Anel | Vazamento: pior de 20 unidades (tolerância 100 %) | ≤ 10 mVpp | EMS SM.pdf p.18 (Ring Modulator) | 6.88 mVpp | sim |
| Envelope | Todos os botões em 0: repetição do trapézio | ~65 Hz (90 % do máximo; PR12) | EMS SM.pdf p.16 (Envelope Shaper); checklist do Cloney | 64.7 Hz | sim |
| Envelope | Trapézio: excursão | −3 V (ligado) a +3 V (desligado) | Handbook; manual do VCS3 | 6 Vpp | sim |
| Envelope | On 10, Attack apertado uma vez: tempo ligado | ≈ 5 s (mínimo absoluto 4 s) | EMS SM.pdf p.16 (Envelope Shaper) | 5 s | sim |
| Envelope | On 10, reciclando sozinho: tempo ligado | 2,5 s (mínimo da especificação) | EMS SM.pdf p.16 (Envelope Shaper) | 2.5 s | sim |
| Envelope | Decay 10: duração da descida | > 15 s | EMS SM.pdf p.16 (Envelope Shaper) | 20 s | sim |
| Envelope | Decay 10, Off 5: recicla sozinho ao fim (espera até o novo ataque) | recicla | EMS SM.pdf p.16 (Envelope Shaper) | 0.498 s | sim |
| Envelope | Off 7: não recicla (espera 40 s depois da descida) | não recicla | EMS SM.pdf p.16 (Envelope Shaper) | -1 s (−1 = nunca) | sim |
| Envelope | Off 10: não recicla | não recicla | EMS SM.pdf p.16 (Envelope Shaper) | -1 s (−1 = nunca) | sim |
| Envelope | Off 0: tempo até o novo ataque | 10 ms (mínimo da especificação) | Handbook | 9.98 ms | sim |
| Envelope | Decay: +0,4 V no CV (incluindo o pino) multiplica o tempo por | 2 (0,4 V/oit) | SOS; Handbook | 2 × | sim |
| Envelope | Vazamento do modulador em repouso, 1,5 Vpp na entrada | ≤ 5 mVpp | EMS SM.pdf p.16 (Envelope Shaper) | 0.567 mVpp | sim |
| Envelope | Com Attack apertado: saída ÷ entrada | ≥ 1 | EMS SM.pdf p.16 (Envelope Shaper) | 1.26 × | sim |
| Envelope | On 10 pressionado: pior de 20 unidades (tolerância 100 %) | ≥ 4 s | EMS SM.pdf p.16 (Envelope Shaper) | 4.28 s | sim |
| Envelope | Decay 10: pior de 20 unidades (tolerância 100 %) | > 15 s | EMS SM.pdf p.16 (Envelope Shaper) | 16.2 s | sim |
| Envelope | Off 7: alguma das 20 unidades recicla? (tolerância 100 %) | nenhuma | EMS SM.pdf p.16 (Envelope Shaper) | -1 s (−1 = nenhuma) | sim |
| Envelope | Vazamento: pior de 20 unidades (tolerância 100 %) | ≤ 5 mVpp | EMS SM.pdf p.16 (Envelope Shaper) | 0.858 mVpp | sim |
| Reverb | Mix 0: ganho de um seno de 1 kHz (seco) | seco | EMS SM.pdf p.13 (Reverberation) | 1 × | sim |
| Reverb | Mix 2: cauda 0,2–0,5 s depois de uma rajada | ainda seco (PR3) | EMS SM.pdf p.13 (Reverberation) | -177 dB | sim |
| Reverb | Mix 10: cauda relativa à rajada | reverberação audível | EMS SM.pdf p.13 (Reverberation) | -12.6 dB | sim |
| Reverb | Mix 10 menos Mix 6 (crescente a partir de 2) | +6 dB (mistura linear) | EMS SM.pdf p.13 (Reverberation) | 6.02 dB | sim |
| Reverb | Mix 2 com +1,5 V no CV de mix: cauda menos a do Mix 10 | −8,5 dB (−2 V = 0 %, +2 V = 100 %) | Handbook | -8.52 dB | sim |
| Reverb | Decaimento da cauda (−60 dB) | até ~2 s | SOS | 1.6 s | sim |
| Reverb | Ceifa com 12 Vpp na entrada: assimetria | simétrica | EMS SM.pdf p.13 (Reverberation) | 0.000874 % | sim |

80 de 80 dentro do alvo.
