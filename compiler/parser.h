#ifndef PARSER_H
#define PARSER_H
#include "tokens.h"
#include "ast.h"

extern FILE *ast_logs;

/* entry point; returns 0 on success, nonzero on syntax error(s) */
int parse(FILE *in, const char *derivation_out_path, const char *ast_out, const char *code_out, const char *semantic_out, const char *symbol_out);
/* global error count the parser collected */
extern int parse_error_count;

/* Add semantic analysis support */
void print_global_symbol_table(void);

/* Global AST root for code generation */
extern AstNode *g_ast_root;

#endif