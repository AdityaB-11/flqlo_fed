CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -pedantic
LDFLAGS ?=

# SDL2 flags via pkg-config, fallback to manual
SDL_CFLAGS := $(shell pkg-config --cflags sdl2 SDL2_ttf 2>/dev/null || echo "-I/usr/include/SDL2")
SDL_LIBS := $(shell pkg-config --libs sdl2 SDL2_ttf 2>/dev/null || echo "-lSDL2 -lSDL2_ttf")

CFLAGS += $(SDL_CFLAGS) -std=c11
LIBS = $(SDL_LIBS) -lm

PREFIX ?= /usr/local
BINDIR ?= $(PREFIX)/bin
DATADIR ?= $(PREFIX)/share
FONTDIR ?= $(DATADIR)/fonts/fliqlo
XScreensaverDir ?= $(DATADIR)/xscreensaver

TARGET = fliqlo
SRC = fliqlo.c

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $< $(LIBS)

install: $(TARGET)
	install -Dm755 $(TARGET) $(DESTDIR)$(BINDIR)/$(TARGET)
	install -Dm644 fliqlo.desktop $(DESTDIR)$(DATADIR)/applications/screensavers/fliqlo.desktop
	@echo ""
	@echo "Installed! To use with xscreensaver, add this to ~/.xscreensaver"
	@echo "under the 'programs:' section:"
	@echo "    fliqlo -root \\n\\"
	@echo ""

uninstall:
	rm -f $(DESTDIR)$(BINDIR)/$(TARGET)
	rm -f $(DESTDIR)$(DATADIR)/applications/screensavers/fliqlo.desktop

clean:
	rm -f $(TARGET)

.PHONY: all install uninstall clean
