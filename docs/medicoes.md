# Medições — alvos de fábrica × plugin

Gerado por `tools/medicoes` (motor 0.1.0). Não editar à mão: o CI regenera este arquivo.

| Bloco | Medição | Alvo | Fonte do alvo | Medido | Passou |
|---|---|---|---|---|---|
| Saídas | Nível 5, rampa do Osc 1 nos dois canais (saída esquerda) | ~1 Vpp | EMS SM.pdf, Output Channels | 1 Vpp | sim |
| Saídas | Nível 5 (saída direita) | ~1 Vpp | EMS SM.pdf, Output Channels | 1 Vpp | sim |
| Saídas | Vazamento com nível 0 | ≤ 5 mVpp | EMS SM.pdf, Output Channels | 2.39 mVpp | sim |
| Saídas | Diferença entre canais, nível 4 (pior de 20 unidades, tolerância 100 %) | dentro de 20 % | EMS SM.pdf, Output Channels | -9 % | sim |
| Saídas | Diferença entre canais, nível 5 (pior de 20 unidades, tolerância 100 %) | dentro de 20 % | EMS SM.pdf, Output Channels | -9 % | sim |
| Saídas | Diferença entre canais, nível 6 (pior de 20 unidades, tolerância 100 %) | dentro de 20 % | EMS SM.pdf, Output Channels | -6.77 % | sim |
| Saídas | Máximo antes de ceifar (THD < 1 %), nível 6, dois canais | ≥ 2,5 Vpp | EMS SM.pdf, Output Channels | 4.22 Vpp | sim |
| Saídas | Filtro de tom em 0, 5 kHz (relativo ao centro) | corta agudos | 13c5a8.pdf p.11 | -12.3 dB | sim |
| Saídas | Filtro de tom em 10, 100 Hz (relativo ao centro) | corta graves | 13c5a8.pdf p.11 | -22 dB | sim |
| Saídas | CV de nível (+1 V no joystick, nível 3) | 15 dB/V (média) | Handbook p.15 | 14.7 dB | sim |
| Entradas | Linha: 2 Vpp na entrada | 4 Vpp | prompt, parte 3 (ganho ×2,13 do esquema) | 4.26 Vpp | sim |
| Entradas | Microfone: 5 mVpp na entrada | ganho ≈ 213 (esquema) | 13c5a8.pdf p.21 | 1.06 Vpp | sim |
| Joystick | Deflexão total, Range 10 | 2 V (decisão; manuais dizem 1,5 V) | prompt | 2 V | sim |
| Medidor | Modo controle, +1 V na fonte | fundo de escala (+1) | Handbook p.15 | 1  | sim |
| Medidor | Modo controle, -0,5 V na fonte | -0,5 (zero no centro) | Handbook p.15 | -0.5  | sim |
| Medidor | Modo sinal, seno de 4 Vpp | fundo de escala (1) | Handbook p.15 | 1  | sim |

16 de 16 dentro do alvo.

## Como ler esta tabela

- **Calibrado × previsto.** Alguns alvos foram usados para *ajustar* o modelo, como a fábrica ajustava os trimpots. Esses passam por construção e servem como trava contra regressões: nível 5 → 1 Vpp, vazamento no nível 0 e a lei de nível do canal. Os outros saem do circuito sem ajuste: carga da matriz, ganho das entradas, filtro de tom, rede de pan e máximo antes de ceifar.
- **Montagem do teste de saída** (como no `EMS SM.pdf`): rampa do Osc 1 em nível máximo (1,5 Vpp, 261 Hz, fonte de 300 Ω), com um pino branco para a coluna A e outro para a coluna C. Como o Osc 1 ainda não existe (etapa 3), uma fonte de teste faz o papel dele.
- **Tolerância:** a diferença entre canais foi medida em 20 "unidades" sorteadas com tolerância de componentes em 100 %.

## CPU

Ainda não medido no Mac. Fica para quando houver osciladores (etapa 3), porque hoje o custo é dominado pelo oversampling, que é pequeno.
