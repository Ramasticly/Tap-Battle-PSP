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

## Executar no PSP

1. Copie `EBOOT.PBP` para `ms0:/PSP/GAME/TCB/`.
2. Coloque os `.pac` em `ms0:/PSP/GAME/TCB/assets/`.
3. Estado atual: visualizador de `.pac`. O nome do pacote vai em `assets/viewer.txt` (ex.: `common`).
   X avança a página e O volta. O log fica em `data/log.txt`.

Os dados do jogo **não** fazem parte do repositório.
