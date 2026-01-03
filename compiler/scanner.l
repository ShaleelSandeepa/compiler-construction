%option noyywrap nodefault yylineno
%option never-interactive nounput
%option outfile="lex.yy.c"
%{
  /* --- C prologue --- */
  /* Define feature test macros BEFORE any includes */
  #define _POSIX_C_SOURCE 200809L  /* For strdup */
  #define _GNU_SOURCE             /* Alternative for some systems */
  
  #include <stdio.h>
  #include <string.h>
  #include <stdlib.h>  /* Make sure this is included for malloc */
  #include <unistd.h> 
  #include "tokens.h"

  /* Fallback implementation of strdup if system doesn't provide it */
  #ifndef HAVE_STRDUP
  static char* my_strdup(const char* s) {
      size_t len = strlen(s) + 1;
      char* p = malloc(len);
      if (p) memcpy(p, s, len);
      return p;
  }
  #define strdup my_strdup
  #endif

  /* Track column position */
  int yycolumn = 1;  /* Make this available to external files */

  /* Symbol table data structures */
  /* Defined in tokens.h */

  /* Add token to symbol table */
  void add_token(const char* lexeme, const char* type, TokenType token_type) {
      if (sym_index < 1000) {
          symbol_table[sym_index].lexeme = strdup(lexeme);
          symbol_table[sym_index].token_type = strdup(type);
          symbol_table[sym_index].line_no = yylineno;
          symbol_table[sym_index].column_no = yycolumn;
          set_tok(token_type, yytext, sym_index);
          sym_index++;
      }
  }

  /* Function to print the symbol table */
  void print_symbol_table() {
      int i;
      char location_str[20];
      printf("\n===== Identified Lexical Elements =====\n");
      printf("+---------------+---------------+---------------+\n");
      printf("| %-13s | %-13s | %-13s |\n", "Lexeme", "Token Type", "Location");
      printf("+---------------+---------------+---------------+\n");
      for (i = 0; i < sym_index; i++) {
          sprintf(location_str, "(%d, %d)", symbol_table[i].line_no, symbol_table[i].column_no);
          printf("| %-13s | %-13s | %-13s |\n",
                 symbol_table[i].lexeme,
                 symbol_table[i].token_type,
                 location_str);
      }
      printf("+---------------+---------------+---------------+\n");
      printf("Identified tokens: %d\n", sym_index);
  }

  /* Helper to update column after each token consumption */
  static void bump_columns(void) {
    yycolumn += yyleng;
  }

  /* Expose yyrestart via scanner_set_input() glue */
  void scanner_set_input(FILE* f);
%}

/* ---------- Patterns ---------- */

/* Identifiers and numbers */
ID        [A-Za-z_][A-Za-z0-9_]*
INT       [0-9]+
FPART     ([0-9]*\.[0-9]+|[0-9]+\.[0-9]*)
EXP       ([eE][+-]?{INT})
FLOAT     (({FPART}{EXP}?)|({INT}{EXP}))

/* Whitespace and newlines */
WS        [ \t\r]+
NEWLINE   \n

/* Comments */
LINECOMM  "//".*
MLCOPEN   "/*"
MLCCLOSE  "*/"

/* Operators & punctuation (match longest first!) */
%%

{WS}            { bump_columns(); /* skip */ }
{NEWLINE}       { yycolumn = 1; /* yylineno auto-updates */ }

{LINECOMM}      { bump_columns(); /* skip // ... to EOL */ }

{MLCOPEN}       {
                   int c, prev = 0, depth = 1;
                   bump_columns();
                   while ((c = input()) != 0) {
                     if (c == '\n') { yylineno++; yycolumn = 1; }
                     else yycolumn++;
                     if (prev == '*' && c == '/') { if (--depth == 0) break; }
                     if (prev == '/' && c == '*') { depth++; }
                     prev = c;
                   }
                 }

"=>"            { add_token(yytext, "T_ARROW", T_ARROW);   bump_columns(); return T_ARROW; }
":="            { add_token(yytext, "T_ASSIGN", T_ASSIGN);  bump_columns(); return T_ASSIGN; }
"=="            { add_token(yytext, "T_EQ", T_EQ);      bump_columns(); return T_EQ; }
"<>"            { add_token(yytext, "T_NE", T_NE);      bump_columns(); return T_NE; }
"<="            { add_token(yytext, "T_LE", T_LE);      bump_columns(); return T_LE; }
">="            { add_token(yytext, "T_GE", T_GE);      bump_columns(); return T_GE; }

"<"             { add_token(yytext, "T_LT", T_LT);      bump_columns(); return T_LT; }
">"             { add_token(yytext, "T_GT", T_GT);      bump_columns(); return T_GT; }
"+"             { add_token(yytext, "T_PLUS", T_PLUS);    bump_columns(); return T_PLUS; }
"-"             { add_token(yytext, "T_MINUS", T_MINUS);   bump_columns(); return T_MINUS; }
"*"             { add_token(yytext, "T_STAR", T_STAR);    bump_columns(); return T_STAR; }
"/"             { add_token(yytext, "T_SLASH", T_SLASH);   bump_columns(); return T_SLASH; }

"("             { add_token(yytext, "T_LPAREN", T_LPAREN);  bump_columns(); return T_LPAREN; }
")"             { add_token(yytext, "T_RPAREN", T_RPAREN);  bump_columns(); return T_RPAREN; }
"{"             { add_token(yytext, "T_LBRACE", T_LBRACE);  bump_columns(); return T_LBRACE; }
"}"             { add_token(yytext, "T_RBRACE", T_RBRACE);  bump_columns(); return T_RBRACE; }
"["             { add_token(yytext, "T_LBRACK", T_LBRACK);  bump_columns(); return T_LBRACK; }
"]"             { add_token(yytext, "T_RBRACK", T_RBRACK);  bump_columns(); return T_RBRACK; }
","             { add_token(yytext, "T_COMMA", T_COMMA);   bump_columns(); return T_COMMA; }
"."             { add_token(yytext, "T_DOT", T_DOT);     bump_columns(); return T_DOT; }
";"             { add_token(yytext, "T_SEMI", T_SEMI);    bump_columns(); return T_SEMI; }
":"             { add_token(yytext, "T_COLON", T_COLON);   bump_columns(); return T_COLON; }

{FLOAT}         { add_token(yytext, "T_FLOATLIT", T_FLOATLIT); bump_columns(); return T_FLOATLIT; }
{INT}           { add_token(yytext, "T_INTLIT", T_INTLIT);   bump_columns(); return T_INTLIT; }

{ID}            {
                  int kt = keyword_token(yytext);
                  if (kt) { 
                    add_token(yytext, tok_type_name((TokenType)kt), (TokenType)kt); bump_columns(); return kt; 
                  }
                  add_token(yytext, "T_ID", T_ID); bump_columns(); return T_ID;
                }

.               {
                  fprintf(stderr, "Lexical error at line %d, col %d: unexpected character '%s'\n",
                          yylineno, yycolumn, yytext);
                  add_token(yytext, "T_ERR", T_ERR);
                  bump_columns();
                  return T_ERR;
                }

%%

/* Allow parser to redirect input to a different FILE* */
void scanner_set_input(FILE* f) {
  yyrestart(f);
}