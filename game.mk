# Regole comuni a PSP e host: i sorgenti del gioco sono quelli della cartella
# src/game. Ne viene generata una copia in $(GEN) con tre piccole sostituzioni:
#  - un accento grave isolato in gioco.c (errore di battitura) viene tolto;
#  - main() diventa CastleMain() (in PSP il main vero avvia prima l'hardware);
#  - i cicli "while (!g_VBlank)" fanno avanzare un frame, perche' non c'e' un
#    interrupt che modifichi la variabile.
GAME_DIR  := src/game
GAME      := gioco inventario nemici stanze_14_29 stanze_01_13 \
             menu audio video_v9990 dati_tile \
             dati_sprite level_defs tiles
GAME_SRC  := $(GAME:%=$(GEN)/%.c)
RUNTIME   := src/platform/msx_runtime.c src/platform/v9_render.c src/platform/psg.c

GAME_FLAGS := -std=gnu11 -O2 -G0 -funsigned-char -fwrapv -fno-strict-aliasing -Wall \
              -Wno-discarded-qualifiers -Wno-unused-variable -Wno-unused-value -Wno-unused-function \
              -Wno-unused-but-set-variable -Wno-pointer-sign -Wno-unknown-pragmas
ifdef MSX_HZ
GAME_FLAGS += -DMSX_HZ=$(MSX_HZ)
endif
GAME_INC   := src/compat $(GAME_DIR) .

$(GEN)/%.c: $(GAME_DIR)/%.c game.mk
	@mkdir -p $(GEN)
	@{ echo '#line 1 "$<"'; sed -e 's/\r$$//' -e 's/^`$$//' \
	  -e 's/^void main()/void CastleMain()/' \
	  -e 's/while (!g_VBlank)/while (!g_VBlank \&\& Runtime_WaitFrame())/' $<; } > $@

# Se i sorgenti cambiano e una sostituzione non trova piu' il testo, meglio fermarsi
.PHONY: check-gen
check-gen: $(GAME_SRC)
	@grep -q '^void CastleMain()' $(GEN)/gioco.c
	@grep -q 'Runtime_WaitFrame' $(GEN)/nemici.c
	@grep -q 'Runtime_WaitFrame' $(GEN)/menu.c
