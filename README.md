# The Castle per PSP

Versione PSP di The Castle, di Nicola Brogelli. L'originale per MSX + V9990, con MSXgl, manuale,
foto e video, e' nel progetto `MSX-THECASTLE`.

## Compilare

Serve [pspdev](https://pspdev.github.io) (Linux o WSL):

```
export PSPDEV=$HOME/pspdev PATH=$HOME/pspdev/bin:/usr/bin:/bin
make
```

Il risultato e' `out/EBOOT.PBP`; i file intermedi vanno in `out/obj/`.

Copiare `out/EBOOT.PBP` in `PSP/GAME/THECASTLE/` sulla Memory Stick (serve un custom firmware),
oppure aprirlo con PPSSPP.

`make MSX_HZ=60` (dopo `make clean`) usa i tempi di un MSX a 60 Hz: gioco e musica 20% piu' veloci.

## Comandi

| PSP | Gioco | Menu |
|---|---|---|
| Croce direzionale / analogico | movimento | selezione |
| X (o Su) | salto | conferma |
| Quadrato / Cerchio | azione: porte, chiavi, oggetti | conferma |
| START | pausa | conferma |
| SELECT | formato: 4:3, schermo pieno, pixel 1:1 | idem |

## Struttura

- `src/game/` - il gioco: logica, stanze, menu, musica e driver V9990, dalla versione MSX
- `src/platform/` - lo strato PSP:
  - `platform_psp.c` video, tasti e audio
  - `msx_runtime.c` VRAM TMS, testo, stati, input, fisica del pawn
  - `v9_render.c` V9990 virtuale in modo P1, disegnata via software
  - `psg.c` emulazione del PSG
  - `platform_host.c`, `host_debug.c` versione di prova per Linux con copione di tasti e
    screenshot (`make -f host.mk`)
- `src/compat/` - sostituti degli header di MSXgl e di `v9990.c`
- `data/` - livelli, grafica, musica
- `assets/` - icona
- `tools/` - generatori di grafica e audio (`psg_audio.py` genera `data/psg/psg_data.h`)
- `out/` - risultato della compilazione (si puo' cancellare: `make` la ricrea)
- `game.mk` - elenco dei sorgenti e piccole sostituzioni fatte sulla copia da compilare

La fisica del pawn deriva da MSXgl di Guillaume 'Aoineko' Blanchard (CC BY-SA).

## Nomi dei file rispetto alla versione MSX

| MSX-THECASTLE | Qui | Contenuto |
|---|---|---|
| `the-castel.c` | `gioco.c` | ciclo principale, stanze, giocatore, collisioni |
| `the-castel.h` | `gioco.h` | costanti e prototipi |
| `the-castel_s3_b1.c` | `inventario.c` | inventario, vite, 2 giocatori |
| `the-castel_s4_b1.c` | `nemici.c` | nemici, piattaforme, punteggio, comandi |
| `the-castel_s6_b1.c` | `stanze_01_13.c` | mappe 1-13 e schermata iniziale (30) |
| `the-castel_s5_b1.c` | `stanze_14_29.c` | mappe 14-29 |
| `the-castel_s7_b1.c` | `menu.c` | menu, classifica, font |
| `the-castel_s8_b1.c` | `audio.c` | musica ed effetti |
| `the-castel_s10_b1.c` | `video_v9990.c` | driver grafico V9990 |
| `the-castel_s11_b1.c` | `dati_tile.c` | tile e fondale |
| `the-castel_s12_b1.c` | `dati_sprite.c` | sprite |

Per portare qui una modifica fatta in `MSX-THECASTLE`, copiare il file in `src/game/` col nuovo nome; in `gioco.c` l'include di `the-castel.h`
diventa `gioco.h`. Gli altri file hanno lo stesso nome.

## Grafica V9990 (GFX9000)

Tutta la grafica (stile arcade anni '80) è generata da `tools/arcade_art.py`, dove ogni
tile e sprite è disegnato in ASCII art o in modo procedurale:

```
python tools/arcade_art.py       # rigenera i PNG in data/v9990/
python tools/v9990_gfx.py convert # PNG -> header C
make                            # in WSL
```

In alternativa si possono ritoccare direttamente i PNG di `data/v9990/` con Aseprite (modalità
indicizzata) e lanciare solo `convert` (non rilanciare `arcade_art.py`, che li sovrascrive):

- `tiles.png` – 256 tile 8x8, indici 0-15. Riservati: 1 nero, 2-4 mattoni (ricolorati per livello
  secondo `palette.json`), 5-7 acqua e 8-10 lava/fiamme (colori che ruotano).
- `sprites.png` – celle 16x16, palette 1 (indici 16-31, giocatore) e 2 (32-47, nemici);
  l'indice 0 di ogni palette è trasparente.
- `background.png` – fondale 256x192 dietro al livello (layer B), indici 0-15.
- `sprites.json` – celle per ogni animazione del giocatore e dei nemici (`right`/`left`).
