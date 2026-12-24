CC       = gcc
CFLAGS   = -Wall -g
INCLUDE  = -Iinclude

SRCDIR  = src
OBJDIR  = obj

TSTDIR = test

SRCS = $(filter-out $(SRCDIR)/parser.c $(SRCDIR)/lexer.c, $(wildcard $(SRCDIR)/*.c)) $(SRCDIR)/parser.c $(SRCDIR)/lexer.c
OBJS = $(patsubst $(SRCDIR)/%.c, $(OBJDIR)/%.o, $(SRCS)) 

TARGET = arc

# Compilation du projet
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $^ -o $@ -lfl

# Regle pour compiler les fichiers objets a partir d'un .c
$(OBJDIR)/%.o: $(SRCDIR)/%.c | $(OBJDIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJDIR):
	mkdir -p $@

# Regle pour le parser
$(SRCDIR)/parser.c $(INCDIR)/parser.h: $(SRCDIR)/parser.y
	bison -d -o $(SRCDIR)/parser.c $<

# Regle pour le lexer
$(SRCDIR)/lexer.c: $(SRCDIR)/lexer.lex 
	flex -o $@ $< 

test:
	@for dir in $(wildcard $(TSTDIR)/*/); do \
		$(MAKE) -C $$dir;                \
	done

# clean
clean:
	rm -f $(OBJS) $(EXEC) $(SRCDIR)/parser.c $(SRCDIR)/lexer.[ch] */*~ *~

.PHONY: all test clean
