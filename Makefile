# The Castle per PSP. Serve pspdev (https://pspdev.github.io):  make  ->  out/EBOOT.PBP
OUT := out
OBJ := $(OUT)/obj
GEN := $(OBJ)/gen
include game.mk

TARGET  = $(OBJ)/the-castle
OBJS    = $(GAME_SRC:.c=.o) $(patsubst src/%.c,$(OBJ)/%.o,$(RUNTIME) src/platform/platform_psp.c)
INCDIR  = $(GAME_INC)
CFLAGS  = $(GAME_FLAGS) -MMD -MP
LIBS    = -lpspgu -lpspaudio -lpspctrl -lpspdisplay

BUILD_PRX       = 1
PSP_EBOOT       = $(OUT)/EBOOT.PBP
PSP_EBOOT_SFO   = $(OBJ)/PARAM.SFO
PSP_EBOOT_TITLE = The Castle
PSP_EBOOT_ICON  = assets/ICON0.PNG
EXTRA_TARGETS   = $(PSP_EBOOT)
EXTRA_CLEAN     = $(GAME_SRC) $(OBJS:.o=.d)

$(shell mkdir -p $(GEN) $(OBJ)/platform)

PSPSDK := $(shell psp-config --pspsdk-path)
.DEFAULT_GOAL := all
all: check-gen
include $(PSPSDK)/lib/build.mak

$(OBJ)/platform/%.o: src/platform/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

# Ricompila cio' che dipende da un header o da un file di data/ modificato
-include $(OBJS:.o=.d)
