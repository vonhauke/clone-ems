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
| Entrada de microfone | Ganho 213 (R159/R158 do esquema) | Seu texto diz ×100 e "50 mV → 5 Vpp". O esquema dá ×213: com 50 mVpp o microfone ceifa. Preciso que você decida (ver abaixo) |
| Polaridade das entradas | Inversoras | Documentado: `13c5a8.pdf` p.20 ("Inverting operational amplifier"); o Handbook usa isso para gerar CV invertida |
| Balística do medidor | 2ª ordem, 1,5 Hz | Suposição (galvanômetro típico) |
| Modo "matriz com buffer" | Não feito | Opcional no plano; fica para depois |
| pluginval no CI | Não feito | Entra numa etapa seguinte |

## Pergunta aberta para o Pedro

- **Ganho do microfone:** o esquema dá ×213 e a especificação da EMS diz "5 mV em 600 Ω", o que dá cerca de 1 Vpp na saída e é coerente com ×213. O "50 mV → 5 Vpp" (×100) do prompt não tem fonte que eu tenha achado. Vou manter ×213, a menos que você tenha a fonte do ×100.
