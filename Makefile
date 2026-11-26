CC = gcc
FLEX = flex
BISON = bison

CFLAGS = -Wall -Wextra -g

TARGET = jsonc_compiler

SOURCES = frontend/ast.c \
          middleend/semantic.c \
          middleend/ir.c \
          middleend/symbol_table.c \
          middleend/tac.c \
          middleend/cfg.c \
          middleend/optimizer.c \
          backend/codegen.c \
          frontend/lex.yy.c \
          frontend/parser.tab.c

all: $(TARGET)

frontend/lex.yy.c: frontend/lexer.l frontend/parser.tab.h
	$(FLEX) -o $@ $<

frontend/parser.tab.c frontend/parser.tab.h: frontend/parser.y
	$(BISON) -d -o frontend/parser.tab.c $<

$(TARGET): frontend/lex.yy.c frontend/parser.tab.c $(SOURCES)
	$(CC) $(CFLAGS) -Ifrontend -Imiddleend -Ibackend -o $@ $(SOURCES)

# Compile JSON file -> generated.c -> generated executable
# usage: make run FILE=tests/valid1.json
FILE ?= tests/valid1.json
run: $(TARGET)
	./$(TARGET) $(FILE) -o generated.c
	$(CC) $(CFLAGS) -Ibackend -o generated generated.c backend/runtime.c
	./generated

test: $(TARGET)
	@sh tests/run_tests.sh

clean:
	rm -f $(TARGET) generated generated.c \
	      frontend/lex.yy.c frontend/parser.tab.c frontend/parser.tab.h

.PHONY: all clean run test
