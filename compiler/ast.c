#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "ast.h"
#include "parser.h"

void deriv_ast(const char *fmt, ...)
{
    if (!ast_logs)
        return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(ast_logs, fmt, ap);
    fputc('\n', ast_logs);
    va_end(ap);
}

AstNode *createAstNode(AstKind kind, TokenInfo tok)
{
    deriv_ast("Creating node: %s [%s]", kind_name(kind), tok.lexeme);
    AstNode *node = malloc(sizeof(AstNode));
    if (!node) {
        printf("Error: Failed to allocate memory for AST node.\n");
        exit(1);
    }
    memset(node, 0, sizeof(AstNode));
    node->kind = kind;
    node->tok = tok;
    node->childCapacity = 4;
    node->children = malloc(sizeof(AstNode *) * node->childCapacity);
    if (!node->children) {
        printf("Error: Failed to allocate memory for AST node children.\n");
        exit(1);
    }
    node->childCount = 0;
    node->sibling = NULL;
    node->sym = NULL;
    return node;
}
void addChild(AstNode *parent, AstNode *child)
{
    if (child == NULL)
        return;
    if (parent->childCount >= parent->childCapacity)
    {
        parent->childCapacity *= 2;  // FIX: Double the capacity
        parent->children = (AstNode **)realloc(parent->children, sizeof(AstNode *) * parent->childCapacity);
    }
    parent->children[parent->childCount++] = child;
}

void destroyAst(AstNode *node)
{
    if (node == NULL)
        return;
    for (int i = 0; i < node->childCount; i++)
    {
        destroyAst(node->children[i]);
    }
    free(node->children);
    destroyAst(node->sibling);
    if (node->type)
        destroyType(node->type);
    free(node);
}

const char *kind_name(AstKind kind) {
    switch (kind) {
        case AST_PROG: return "Program";
        case AST_CLASS_DECL: return "ClassDecl";
        case AST_IMPL_DEF: return "ImplDef";
        case AST_FUNC_DEF: return "FuncDef";
        case AST_FUNC_DECL: return "FuncDecl";
        case AST_FUNC_HEAD: return "FuncHead";
        case AST_VAR_DECL: return "VarDecl";
        case AST_LOCAL_VAR_DECL: return "LocalVarDecl";
        case AST_ATTRIBUTE_DECL: return "AttributeDecl";
        case AST_ASSIGN: return "Assign";
        case AST_EXPR: return "Expr";
        case AST_ARITH_EXPR: return "ArithExpr";
        case AST_TERM: return "Term";
        case AST_FACTOR: return "Factor";
        case AST_PRIMARY: return "Primary";
        case AST_VARIABLE: return "Variable";
        case AST_ID_NEST: return "IdNest";
        case AST_INDICE: return "Indice";
        case AST_A_PARAMS: return "AParams";
        case AST_F_PARAMS: return "FParams";
        case AST_STAT_BLOCK: return "StatBlock";
        case AST_STATEMENT: return "Statement";
        case AST_SIMPLE_STMT: return "SimpleStmt";
        case AST_RETURN_STMT: return "ReturnStmt";
        case AST_IF_STMT: return "IfStmt";
        case AST_WHILE_STMT: return "WhileStmt";
        case AST_READ_STMT: return "ReadStmt";
        case AST_WRITE_STMT: return "WriteStmt";
        case AST_MEMBER_DECL_LIST: return "MemberDeclList";
        case AST_VISIBILITY: return "Visibility";
        case AST_ISA: return "Isa";
        case AST_ID_LIST: return "IdList";
        case AST_ARRAY_SIZE: return "ArraySize";
        case AST_TYPE: return "Type";
        case AST_SIGN: return "Sign";
        case AST_BINOP: return "BinaryOp";
        case AST_UNOP: return "UnaryOp";
        case AST_LIST: return "List";
        case AST_INTLIT: return "IntLit";
        case AST_FLOATLIT: return "FloatLit";
        case AST_ID: return "Id";
        case AST_SELF: return "Self";
        case AST_F_CALL: return "FuncCall";
        case AST_THEN: return "Then";
        case AST_ELSE: return "Else";
        case AST_BLOCK: return "Block";
        default: return "Unknown";
    }
}