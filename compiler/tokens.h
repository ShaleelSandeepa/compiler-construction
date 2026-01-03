// Unchanged, but add extern void print_symbol_table(void); already there
#ifndef TOKENS_H
#define TOKENS_H
#include <stdio.h>
#ifdef __cplusplus
extern "C"
{
#endif
    typedef enum
    {
        T_CLASS = 256,
        T_IMPLEMENT,
        T_CONSTRUCT,
        T_FUNC,
        T_PUBLIC,
        T_PRIVATE,
        T_ATTRIBUTE,
        T_INTEGER_T,
        T_FLOAT_T,
        T_VOID_T,
        T_SELF,
        T_LOCAL,
        T_RETURN,
        T_READ,
        T_WRITE,
        T_IF,
        T_THEN,
        T_ELSE,
        T_WHILE,
        T_ISA,
        T_OR,
        T_AND,
        T_NOT,
        T_ASSIGN,
        T_EQ,
        T_NE,
        T_LE,
        T_GE,
        T_LT,
        T_GT,
        T_PLUS,
        T_MINUS,
        T_STAR,
        T_SLASH,
        T_LPAREN,
        T_RPAREN,
        T_LBRACE,
        T_RBRACE,
        T_LBRACK,
        T_RBRACK,
        T_COMMA,
        T_DOT,
        T_SEMI,
        T_COLON,
        T_ARROW,
        T_FLOATLIT,
        T_INTLIT,
        T_ID,
        T_EOF_TOKEN,
        T_ERR
    } TokenType;
    
    typedef struct
    {
        TokenType type;
        char lexeme[256];
        int line;
        int col;
        int sym_index;
    } TokenInfo;

    extern TokenInfo g_last_tok;

    void set_tok(TokenType t, const char* yytext, int sym_index);
    const char *tok_name(TokenType t);
    const char *tok_type_name(TokenType t);
    int keyword_token(const char* s);

    int yylex(void);
    extern char *yytext;
    extern int yylineno;
    extern int yycolumn;
    void scanner_set_input(FILE *f);
    void print_symbol_table(void);

    // Symbol structure
    typedef struct {
        char* lexeme;
        char* token_type;
        int line_no;
        int column_no;
    } SymbolItem;

    // Symbol table and its size
    extern SymbolItem symbol_table[1000];
    extern int sym_index;

#ifdef __cplusplus
}
#endif
#endif