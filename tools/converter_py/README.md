# Conversor de assets em Python (Termux / celular)

`tb_converter.py` faz a mesma conversão do conversor Java (`tools/converter`), em um arquivo só.
Dá para converter no próprio celular, com o Termux.

Saída **idêntica byte a byte** à do Java em tudo que é sem perda:
- containers `.pac`;
- texturas 8888 e paletas exatas;
- recorte (PTX2).

Na quantização CLUT8 (padrão) o algoritmo é o mesmo, mas as cores escolhidas podem variar um pouco
(no teste com os assets do jogo deu a mesma qualidade, PSNR médio 45,2 dB).

## Termux (Android)

```sh
pkg install python python-numpy python-pillow ffmpeg   # uma vez
termux-setup-storage                                   # uma vez: libera o acesso a /storage/emulated/0
python /storage/emulated/0/Download/Conversor/tb_converter.py
```

Sem argumentos, o script pergunta, nesta ordem:
1. a pasta de origem;
2. a de destino (padrão: a pasta `assets` do jogo, quando a origem é `.../assets/assets`);
3. a qualidade (1 = CLUT8, 2 = 8888);
4. o arquivo do relatório;
5. a confirmação.

Enter aceita o valor entre colchetes. Destino igual à origem é recusado, para não sobrescrever os
originais.

- **numpy** é obrigatório.
- **Pillow** é opcional: decodifica PNG mais rápido. Sem ele, um decodificador próprio dá o mesmo
  resultado.
- **ffmpeg** é opcional: converte os efeitos `se_NN.ogg` para WAV, como o Java. Sem ele o `.ogg` é
  copiado e o jogo decodifica sozinho ao carregar, só um pouco mais devagar.

Se o destino não for a pasta do jogo, copie o conteúdo dele para:
- PSP: `PSP/GAME/TapBattle/assets/`;
- PC: `assets/` ao lado do executável.

## PC (Windows/Linux/macOS)

```sh
pip install numpy pillow
python tb_converter.py                                   # pergunta as pastas
python tb_converter.py "C:\apk\assets" "C:\saida"        # ou direto, sem perguntas
```

## Opções (linha de comando)

Com argumentos o script não pergunta nada (útil em scripts):
`python tb_converter.py <origem> <destino> [opções]`. Os colchetes indicam o que é opcional; não se
digitam.

| Opção | |
|---|---|
| `--tex 8888` | sem quantização (sem perda, mas 4x mais memória; pode não caber no PSP) |
| `--pac arquivo.pac <destino>` | converte um `.pac` só |
| `--report r.txt` | onde gravar o relatório (padrão: `<destino>/relatorio_conversao.txt`) |
| `--verbose` | uma linha por textura |

**Limitação:** pastas de pack extraídas pelo Compiler não são compiladas aqui. Use os `.pac` (ou o
conversor Java, que usa a biblioteca do Compiler).

## Testes

`python3 tools/converter_py/test_tb_converter.py` compara com o conversor Java (precisa do jar em
`tools/converter/target/`): PNG de todos os tipos (paleta, cinza 1/2/4/8 bits, 16 bits, Adam7,
tRNS), `spr`, `wav` e tipos desconhecidos. A saída tem que ser idêntica.
