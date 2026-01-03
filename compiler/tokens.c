#include "tokens.h"
#include <string.h>

extern int yylineno;  /* From Flex */
extern int yycolumn;  /* From scanner.l */
extern char* yytext;  /* From Flex */

// Define the symbol table and its index
SymbolItem symbol_table[1000];
int sym_index = 0;

TokenInfo g_last_tok = {0};

/* The scanner will maintain line/col internally; if you already track
 * them in scanner.l, you can call set_tok_linecol() instead.
 * Here we just capture lexeme; line/col can be wired in later if desired.
 */
void set_tok(TokenType t, const char* yytext, int sym_index) {
  g_last_tok.type = t;
  strncpy(g_last_tok.lexeme, yytext ? yytext : "", sizeof(g_last_tok.lexeme)-1);
  g_last_tok.lexeme[sizeof(g_last_tok.lexeme)-1] = '\0';
  /* If your scanner tracks line/col, you can expose setter hooks and fill them here. */
  g_last_tok.line = yylineno;
  g_last_tok.col = yycolumn;
  g_last_tok.sym_index = sym_index;
}

const char* tok_type_name(TokenType t) {
  switch (t) {
      case T_CLASS: return "T_CLASS";
      case T_IMPLEMENT: return "T_IMPLEMENT";
      case T_CONSTRUCT: return "T_CONSTRUCT";
      case T_FUNC: return "T_FUNC";
      case T_PUBLIC: return "T_PUBLIC";
      case T_PRIVATE: return "T_PRIVATE";
      case T_ATTRIBUTE: return "T_ATTRIBUTE";
      case T_INTEGER_T: return "T_INTEGER_T";
      case T_FLOAT_T: return "T_FLOAT_T";
      case T_VOID_T: return "T_VOID_T";
      case T_SELF: return "T_SELF";
      case T_LOCAL: return "T_LOCAL";
      case T_RETURN: return "T_RETURN";
      case T_READ: return "T_READ";
      case T_WRITE: return "T_WRITE";
      case T_IF: return "T_IF";
      case T_THEN: return "T_THEN";
      case T_ELSE: return "T_ELSE";
      case T_WHILE: return "T_WHILE";
      case T_ISA: return "T_ISA";
      case T_OR: return "T_OR";
      case T_AND: return "T_AND";
      case T_NOT: return "T_NOT";
      case T_ASSIGN: return "T_ASSIGN";
      case T_EQ: return "T_EQ";
      case T_NE: return "T_NE";
      case T_LE: return "T_LE";
      case T_GE: return "T_GE";
      case T_LT: return "T_LT";
      case T_GT: return "T_GT";
      case T_PLUS: return "T_PLUS";
      case T_MINUS: return "T_MINUS";
      case T_STAR: return "T_STAR";
      case T_SLASH: return "T_SLASH";
      case T_LPAREN: return "T_LPAREN";
      case T_RPAREN: return "T_RPAREN";
      case T_LBRACE: return "T_LBRACE";
      case T_RBRACE: return "T_RBRACE";
      case T_LBRACK: return "T_LBRACK";
      case T_RBRACK: return "T_RBRACK";
      case T_COMMA: return "T_COMMA";
      case T_DOT: return "T_DOT";
      case T_SEMI: return "T_SEMI";
      case T_COLON: return "T_COLON";
      case T_FLOATLIT: return "T_FLOATLIT";
      case T_INTLIT: return "T_INTLIT";
      case T_ID: return "T_ID";
      case T_EOF_TOKEN: return "T_EOF_TOKEN";
      case T_ERR: return "T_ERR";
      case T_ARROW: return "T_ARROW";
      default: return "UNKNOWN_TOKEN";
  }
}

const char* tok_name(TokenType t) {
  switch (t) {
    case T_CLASS: return "class";
    case T_IMPLEMENT: return "implement";
    case T_CONSTRUCT: return "constructor";
    case T_FUNC: return "func";
    case T_PUBLIC: return "public";
    case T_PRIVATE: return "private";
    case T_ATTRIBUTE: return "attribute";
    case T_INTEGER_T: return "integer";
    case T_FLOAT_T: return "float";
    case T_VOID_T: return "void";
    case T_SELF: return "self";
    case T_LOCAL: return "local";
    case T_RETURN: return "return";
    case T_READ: return "read";
    case T_WRITE: return "write";
    case T_IF: return "if";
    case T_THEN: return "then";
    case T_ELSE: return "else";
    case T_WHILE: return "while";
    case T_ISA: return "isa";
    case T_OR: return "or";
    case T_AND: return "and";
    case T_NOT: return "not";
    case T_ASSIGN: return ":=";
    case T_EQ: return "==";
    case T_NE: return "<>";
    case T_LE: return "<=";
    case T_GE: return ">=";
    case T_LT: return "<";
    case T_GT: return ">";
    case T_PLUS: return "+";
    case T_MINUS: return "-";
    case T_STAR: return "*";
    case T_SLASH: return "/";
    case T_LPAREN: return "(";
    case T_RPAREN: return ")";
    case T_LBRACE: return "{";
    case T_RBRACE: return "}";
    case T_LBRACK: return "[";
    case T_RBRACK: return "]";
    case T_COMMA: return ",";
    case T_DOT: return ".";
    case T_SEMI: return ";";
    case T_COLON: return ":";
    case T_FLOATLIT: return "floatLit";
    case T_INTLIT: return "intLit";
    case T_ID: return "id";
    case T_EOF_TOKEN: return "EOF";
    case T_ERR: return "LEXERR";
    case T_ARROW: return "=>";
    default: return "<?>"; }
}

/* Map identifier text to keyword token (returns 0 if not a keyword) */
int keyword_token(const char* s) {
  /* match EXACT keyword set used by your language */
  if (strcmp(s,"class")==0)       return T_CLASS;
  if (strcmp(s,"implement")==0)   return T_IMPLEMENT;
  if (strcmp(s,"constructor")==0)   return T_CONSTRUCT;
  if (strcmp(s,"func")==0)        return T_FUNC;
  if (strcmp(s,"public")==0)      return T_PUBLIC;
  if (strcmp(s,"private")==0)     return T_PRIVATE;
  if (strcmp(s,"attribute")==0)   return T_ATTRIBUTE;
  if (strcmp(s,"integer")==0)     return T_INTEGER_T;
  if (strcmp(s,"float")==0)       return T_FLOAT_T;
  if (strcmp(s,"void")==0)        return T_VOID_T;
  if (strcmp(s,"self")==0)        return T_SELF;
  if (strcmp(s,"local")==0)       return T_LOCAL;
  if (strcmp(s,"return")==0)      return T_RETURN;
  if (strcmp(s,"read")==0)        return T_READ;
  if (strcmp(s,"write")==0)       return T_WRITE;
  if (strcmp(s,"if")==0)          return T_IF;
  if (strcmp(s,"then")==0)        return T_THEN;
  if (strcmp(s,"else")==0)        return T_ELSE;
  if (strcmp(s,"while")==0)       return T_WHILE;
  if (strcmp(s,"isa")==0)         return T_ISA;
  if (strcmp(s,"or")==0)          return T_OR;
  if (strcmp(s,"and")==0)         return T_AND;
  if (strcmp(s,"not")==0)         return T_NOT;
  return 0;
}

/* Flex convenience: allow parser to switch input. Provide a weak symbol here; 
   implement in scanner.l if you want (e.g., by calling yyrestart). */
__attribute__((weak))
void scanner_set_input(FILE* f) { (void)f; }
