CC = gcc

HOMEDIR = ../..
SRCDIR = $(HOMEDIR)/src
OBJDIR = $(HOMEDIR)/obj

CFLAGS = -Wall -g -I$(SRCDIR)

BIN = ast_test

all: $(BIN)

.PHONY: all test clean

$(BIN): ast_test.c $(OBJDIR)/ast.o $(SRCDIR)/ast.h
	$(CC) $(CFLAGS) $^ -o $@

$(OBJDIR)/%.o: $(SRCDIR)/%.c 
	$(CC) $(CFLAGS) -c $< -o $@

test:
	$(MAKE) -c test/ast/
	./$(BIN)

clean:
	rm -f *~ 
