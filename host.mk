# Versione di prova per Linux/WSL:  make -f host.mk  ->  out/castle_host
GEN := out/obj/gen-host
.DEFAULT_GOAL := out/castle_host
include game.mk
out/castle_host: $(GAME_SRC) $(RUNTIME) src/platform/platform_host.c src/platform/host_debug.c $(wildcard src/*/*.h src/compat/*) | check-gen
	gcc $(filter-out -G0,$(GAME_FLAGS)) -g -fsanitize=address,undefined -fno-sanitize-recover=address \
	  $(GAME_INC:%=-I%) -o $@ $(filter %.c,$(filter-out src/compat/%,$^))
