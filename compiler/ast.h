#ifndef AST_H
#define AST_H
#include "tokens.h"
#include "symtab.h" // For Type and Symbol
typedef enum
{
    AST_PROG,
    AST_CLASS_DECL,
    AST_IMPL_DEF,
    AST_FUNC_DEF,
    AST_FUNC_HEAD,
    AST_VAR_DECL,
    AST_LOCAL_VAR_DECL,
    AST_ATTRIBUTE_DECL,
    AST_ASSIGN,
    AST_EXPR,
    AST_ARITH_EXPR,
    AST_TERM,
    AST_FACTOR,
    AST_PRIMARY,
    AST_VARIABLE,
    AST_ID_NEST,
    AST_INDICE,
    AST_A_PARAMS,
    AST_F_PARAMS,
    AST_STAT_BLOCK,
    AST_STATEMENT,
    AST_SIMPLE_STMT,
    AST_RETURN_STMT,
    AST_IF_STMT,
    AST_WHILE_STMT,
    AST_READ_STMT,
    AST_WRITE_STMT,
    AST_MEMBER_DECL_LIST,
    AST_VISIBILITY,
    AST_ISA,
    AST_ID_LIST,
    AST_ARRAY_SIZE,
    AST_TYPE,
    AST_SIGN,
    AST_BINOP, // For binary operations
    AST_UNOP,  // For unary operations
    AST_LIST,  // For generic lists
    AST_INTLIT,
    AST_FLOATLIT,
    AST_ID,
    AST_SELF,
    AST_FUNC_DECL, // For function declarations without body
    AST_F_CALL,   // For function calls
    AST_THEN,
    AST_ELSE,
    AST_BLOCK,
} AstKind;
typedef struct AstNode
{
    AstKind kind;
    TokenInfo tok;
    struct AstNode **children;
    int childCount;
    int childCapacity;
    struct AstNode *sibling;
    Symbol *sym;
    Type *type;
    int op; // For operators, store TokenType
} AstNode;
AstNode *createAstNode(AstKind kind, TokenInfo tok);
void addChild(AstNode *parent, AstNode *child);
void destroyAst(AstNode *node);
const char* kind_name(AstKind kind);

void deriv_ast(const char *fmt, ...);

#endif