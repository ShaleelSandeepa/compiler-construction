LEX     = flex
CC      = gcc
CFLAGS  = -Wall -Wextra -std=c11 -O2

OBJS = lex.yy.o tokens.o parser.o main.o ast.o symtab.o semantic.o codegen.o

all: parser
lex.yy.c: scanner.l
	$(LEX) -o $@ scanner.l
parser: $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)
tokens.o: tokens.c tokens.h
parser.o: parser.c parser.h tokens.h ast.h symtab.h codegen.h
main.o: main.c parser.h tokens.h codegen.h
ast.o: ast.c ast.h
symtab.o: symtab.c symtab.h
scanner_glue.o: scanner_glue.c tokens.h
semantic.o: semantic.c semantic.h utils.h
codegen.o: codegen.c codegen.h ast.h symtab.h utils.h
clean:
	rm -f parser lex.yy.c *.o
	rm -rf out/*