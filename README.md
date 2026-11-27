# Tap Battle PSP

Port para PSP (homebrew) do Tap Battle Android. O plano e as decisões estão em [docs/PLANO.md](docs/PLANO.md).

## Build

PSP (requer [pspdev](https://pspdev.github.io/) com `psp-config` no PATH):

```sh
make            # gera EBOOT.PBP
```

PC (testes, sem emulador):

```sh
make -f Makefile.host
TB_ASSETS=/caminho/assets TB_PAC=common TB_SHOT=out.ppm ./build/host/tapbattle_host
```

Testes do runtime no PC: `make -f Makefile.host all`, depois
`TB_ASSETS=<saida do conversor> TB_DATA=<pasta vazia> ./build/host/test_runtime`.

Teste no PPSSPP sem janela (ver `docs/PLANO.md`):

```sh
PPSSPP=/caminho/PPSSPPHeadless NAND=/caminho/ppsspp/assets ASSETS=psp_assets tools/psp/run_headless.sh
```

## Assets

Converta os assets com o conversor Java ([tools/converter](tools/converter/README.md)):

```sh
cd tools/converter && mvn -q package
java -jar target/tb-converter.jar --in "Tap Battle/assets" --out psp_assets
```

## Executar no PSP

Alvo: PSP-2000/3000/Go ou PPSSPP. O PSP-1000 não tem memória suficiente.


1. Copie `EBOOT.PBP` para `ms0:/PSP/GAME/TCB/`.
2. Coloque a saída do conversor em `ms0:/PSP/GAME/TCB/assets/`.
3. Estado atual: visualizador de `.pac`. O nome do pacote vai em `assets/viewer.txt` (ex.: `common`).
   X avança a página e O volta; o analógico move o cursor. O log fica em `data/log.txt`.
4. No PPSSPP: crie `emushot.txt` na pasta do jogo com um número de quadro para gravar uma captura nele.

Os dados do jogo **não** fazem parte do repositório.
