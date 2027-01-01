HOMEDIR = ../..
ARC     = $(HOMEDIR)/arc
OPT     =
SIM     =

MODULES  = librairieapp.algo app.algo
SOLO     = $(filter-out $(MODULES), $(wildcard *.algo))
SOLO_RAM = $(SOLO:.algo=.ram)

.PHONY: all build_arc solo sep_app check test clean

all: build_arc solo sep_app check

build_arc:
	$(MAKE) -C $(HOMEDIR) arc

solo: build_arc $(SOLO_RAM)

%.ram: %.algo build_arc
	$(ARC) $(OPT) $< -o $@

sep_app: build_arc
	@if [ -f librairieapp.algo ] && [ -f app.algo ]; then \
		$(ARC) -c $(OPT) librairieapp.algo -o librairieapp.o && \
		$(ARC) -c $(OPT) app.algo -o app.o && \
		$(ARC) app.o librairieapp.o -o app1.ram && \
		$(ARC) librairieapp.o app.o -o app2.ram; \
	fi

check: build_arc solo sep_app
	@rams="$$(ls *.ram 2>/dev/null)"; \
	if [ -n "$$rams" ]; then \
		if grep -nE "REL:|RET:|GLOB:|JUMP -1|JUMP [a-zA-Z]" $$rams; then \
			echo "KO : marqueur non resolu"; exit 1; \
		else \
			echo "OK : aucun marqueur non resolu"; \
		fi; \
	fi

test: check
	@for f in *.ram; do \
		[ -f "$$f" ] || continue; \
		echo "=== $$f ==="; \
		if [ -n "$(SIM)" ]; then $(SIM) "$$f"; fi; \
	done

clean:
	rm -f *.o *.ram *~
