CC = gcc

HOMEDIR = ../..
SRCDIR = $(HOMEDIR)/src
OBJDIR = $(HOMEDIR)/obj

CFLAGS = -Wall -g -I$(SRCDIR)

BIN = codegen_test

all: $(BIN)

.PHONY: all test clean

$(BIN): codegen_test.c $(OBJDIR)/ast.o $(SRCDIR)/ast.h\
	 $(OBJDIR)/tabsymb.o $(SRCDIR)/tabsymb.h\
	 $(OBJDIR)/semantic.o $(SRCDIR)/semantic.h\
 	 $(OBJDIR)/codegen.o $(SRCDIR)/codegen.h
	 $(CC) $(CFLAGS) $^ -o $@

$(OBJDIR)/%.o: $(SRCDIR)/%.c 
	$(CC) $(CFLAGS) -c $< -o $@

test:
	$(MAKE) -c test/codegen/
	./$(BIN)

clean:
	rm -f *~ 
