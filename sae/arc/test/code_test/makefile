HOMEDIR = ../..
ARC     = $(HOMEDIR)/arc
SIM     =

MODULES  = librairieapp.algo app.algo
SOLO     = $(filter-out $(MODULES), $(wildcard *.algo))

SOLO_O0 = $(SOLO:.algo=.ram)
SOLO_O1 = $(SOLO:.algo=_O1.ram)
SOLO_O2 = $(SOLO:.algo=_O2.ram)

.PHONY: all build_arc o0 o1 o2 sep_o0 sep_o1 sep_o2 check test clean

all: build_arc o0 o1 o2 check

build_arc:
	$(MAKE) -C $(HOMEDIR) arc

# --- Fichiers autonomes ---
o0: build_arc $(SOLO_O0) sep_o0
o1: build_arc $(SOLO_O1) sep_o1
o2: build_arc $(SOLO_O2) sep_o2

%.ram: %.algo build_arc
	$(ARC) $< -o $@

%_O1.ram: %.algo build_arc
	$(ARC) -O1 $< -o $@

%_O2.ram: %.algo build_arc
	$(ARC) -O2 $< -o $@

# --- Compilation separee (librairieapp.algo + app.algo) ---
sep_o0: build_arc
	@if [ -f librairieapp.algo ] && [ -f app.algo ]; then \
		$(ARC) -c librairieapp.algo -o librairieapp_O0.o && \
		$(ARC) -c app.algo -o app_O0.o && \
		$(ARC) app_O0.o librairieapp_O0.o -o app1.ram && \
		$(ARC) librairieapp_O0.o app_O0.o -o app2.ram; \
	fi

sep_o1: build_arc
	@if [ -f librairieapp.algo ] && [ -f app.algo ]; then \
		$(ARC) -c -O1 librairieapp.algo -o librairieapp_O1.o && \
		$(ARC) -c -O1 app.algo -o app_O1.o && \
		$(ARC) app_O1.o librairieapp_O1.o -o app1_O1.ram && \
		$(ARC) librairieapp_O1.o app_O1.o -o app2_O1.ram; \
	fi

sep_o2: build_arc
	@if [ -f librairieapp.algo ] && [ -f app.algo ]; then \
		$(ARC) -c -O2 librairieapp.algo -o librairieapp_O2.o && \
		$(ARC) -c -O2 app.algo -o app_O2.o && \
		$(ARC) app_O2.o librairieapp_O2.o -o app1_O2.ram && \
		$(ARC) librairieapp_O2.o app_O2.o -o app2_O2.ram; \
	fi

check: build_arc o0 o1 o2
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
