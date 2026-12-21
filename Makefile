# PSP build: make   (needs PSPDEV, e.g. /opt/pspsdk/pspdev, with psp-config on PATH)
TARGET = lantern
OBJS = src/main.o src/gfx.o src/data.o src/ui.o src/plat_psp.o src/sctrl_stubs.o

PSPBIN = $(shell psp-config --psp-prefix)/bin
INCDIR = src
CFLAGS = -O2 -G0 -Wall -Wno-format-truncation $(shell $(PSPBIN)/sdl2-config --cflags)
ASFLAGS = $(CFLAGS)
LIBS = $(filter-out -pthread,$(shell psp-pkg-config --static --libs SDL2_ttf SDL2_mixer SDL2_image sdl2)) -lharfbuzz -lfreetype -lstdc++ -lpthread -lpsprtc -lpsppower -lm

BUILD_PRX = 1
EXTRA_TARGETS = EBOOT.PBP
PSP_EBOOT_TITLE = Anna'\''s Menu
PSP_EBOOT_ICON = data/ICON0.PNG

PSPSDK = $(shell psp-config --pspsdk-path)
include $(PSPSDK)/lib/build.mak
