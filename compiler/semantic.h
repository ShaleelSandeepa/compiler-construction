#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"
#include "symtab.h"
#include <stdio.h>

// Semantic analysis context
typedef struct SemanticContext {
    SymTable *currentScope;
    SymTable *globalScope;
    Symbol *currentClass;
    Symbol *currentFunction;
    FILE *errorFile;
    FILE *symtabFile;
    int errorCount;
} SemanticContext;

// Main semantic analysis functions
int performSemanticAnalysis(AstNode *ast, const char *symtab_out, const char *error_out);

// Phase 1: Symbol table generation
void buildSymbolTables(AstNode *node, SemanticContext *ctx);

// Phase 2: Semantic checking and type checking
void performSemanticChecking(AstNode *node, SemanticContext *ctx);

// Traversal functions for symbol table generation
void buildClassDecl(AstNode *node, SemanticContext *ctx);
void buildFuncDef(AstNode *node, SemanticContext *ctx);
void buildFuncDecl(AstNode *node, SemanticContext *ctx);
void buildImplDef(AstNode *node, SemanticContext *ctx);
void buildVarDecl(AstNode *node, SemanticContext *ctx);
void buildAttributeDecl(AstNode *node, SemanticContext *ctx);
void buildFuncCall(AstNode *node, SemanticContext *ctx);

// Traversal functions for semantic checking
void checkAssignment(AstNode *node, SemanticContext *ctx);
void checkAssignmentVariables(AstNode *node, SemanticContext *ctx);
void checkFunctionCall(AstNode *node, SemanticContext *ctx);
void checkVariable(AstNode *node, SemanticContext *ctx);
void checkExpression(AstNode *node, SemanticContext *ctx);
void checkReturnStmt(AstNode *node, SemanticContext *ctx);

// Helper functions
Type* getExpressionType(AstNode *node, SemanticContext *ctx);
Symbol* lookupVariableInScope(const char *name, SemanticContext *ctx);
Symbol* lookupFunctionInScope(const char *name, SemanticContext *ctx);
void semanticError(SemanticContext *ctx, int line, int col, const char *fmt, ...);
void processLocalDeclarations(AstNode *node, SemanticContext *ctx);

// Symbol table output
void outputSymbolTable(SymTable *table, FILE *out, int depth);

#endif
