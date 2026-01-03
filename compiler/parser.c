#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdbool.h>
#include "parser.h"
#include "ast.h"
#include "symtab.h"
#include "utils.h"
#include "semantic.h"
#include "codegen.h"

/* ------------ parser state ------------ */
static FILE* g_deriv = NULL;
FILE *ast_logs = NULL;
AstNode *g_ast_root = NULL;  /* Global AST root for code generation */

static int lookahead;
/* current token code */
static int at_eof = 0;
int parse_error_count = 0;
int semantic_error_count = 0;

/* ------------ utilities ------------ */
static void deriv(const char *fmt, ...)
{
    if (!g_deriv)
        return;
    va_list ap;
    va_start(ap, fmt);
    vfprintf(g_deriv, fmt, ap);
    fputc('\n', g_deriv);
    va_end(ap);
}

static void syntax_error(const char *msg)
{
    fprintf(stderr, "Syntax error : line[%d] col[%d] : near token [%s]: %s\n", g_last_tok.line, g_last_tok.col, tok_name((TokenType)lookahead), msg);
    deriv("     Syntax error : line[%d] col[%d] : near token [%s]: %s", g_last_tok.line, g_last_tok.col, tok_name((TokenType)lookahead), msg);
    parse_error_count++;
}
/* Advance one token */
static void advance(void)
{
    int t = yylex();
    if (t == 0)
    {
        lookahead = T_EOF_TOKEN;
        at_eof = 1;
    }
    else
        lookahead = t;
}
/* match a specific terminal */
static int match(TokenType t)
{
    if (lookahead == (int)t)
    {
        advance();
        return 1;
    }
    char buf[128];
    snprintf(buf, sizeof(buf), "expected '%s'", tok_name(t));
    syntax_error(buf);
    return 0;
}
/* helpers to test current token */
static int is_addop(int t) { return t == T_PLUS || t == T_MINUS || t == T_OR; }
static int is_mulop(int t) { return t == T_STAR || t == T_SLASH || t == T_AND; }
static int is_relop(int t)
{
    return t == T_EQ || t == T_NE || t == T_LT || t == T_GT || t == T_LE || t == T_GE;
}
/* panic-mode: skip tokens until a token in this small set appears */
static void sync_to(const TokenType *set, int n) __attribute__((unused));
static void sync_to(const TokenType *set, int n)
{
    while (!at_eof)
    {
        for (int i = 0; i < n; i++)
            if (lookahead == (int)set[i])
                return;
        advance();
    }
}
/* Forward decls for all nonterminals */
static AstNode *prog(void);
static AstNode *classOrImplOrFuncList(void);
static AstNode *classOrImplOrFunc(void);
static AstNode *classDecl(void);
static AstNode *isaIdSection(void);
static AstNode *idList(void);
static AstNode *memberDeclList(void);
static AstNode *visibility(void);
static AstNode *memberDecl(void);
static AstNode *attributeDecl(void);
static AstNode *funcDecl(void);
static AstNode *funcHead(void);
static AstNode *returnType(void);
static AstNode *implDef(void);
static AstNode *funcDefList(void);
static AstNode *funcDef(void);
static AstNode *funcBody(void);
static AstNode *varDeclOrStmtList(void);
static AstNode *varDeclOrStmt(void);
static AstNode *localVarDecl(void);
static AstNode *varDecl(void);
static AstNode *arraySizeList(void);
static AstNode *arraySize(void);
static AstNode *typeNT(void);
static AstNode *statement(void);
static AstNode *simpleStmt(void);
static AstNode *assignOrCall(void);
static AstNode *afterId(AstNode *firstId);
static AstNode *statBlock(void);
static AstNode *statementList(void);
static AstNode *expr(void);
static AstNode *expr_prime(void);
static AstNode *arithExpr(void);
static AstNode *arithExpr_prime(void);
static AstNode *term(void);
static AstNode *term_prime(void);
static AstNode *factor(void);
static AstNode *sign(void);
static AstNode *primary(void);
static AstNode *primaryTail(void);
static AstNode *variable(void);
static AstNode *idnestList(void);
static AstNode *idnest(void);
static AstNode *idnestDot(void);
static AstNode *idOrSelf(void);
static AstNode *indiceList(void);
static AstNode *indice(void);
static AstNode *aParams(void);
static AstNode *aParamsTailList(void);
static AstNode *aParamsTail(void);
static AstNode *fParams(void);
static AstNode *fParamsTailList(void);
static AstNode *fParamsTail(void);

/* ----------------- Grammar ----------------- */
/* prog → classOrImplOrFuncList */
static AstNode *prog(void)
{
    deriv("prog → classOrImplOrFuncList");
    AstNode *node = createAstNode(AST_PROG, g_last_tok);
    AstNode *list = classOrImplOrFuncList();
    addChild(node, list);
    return node;
}
/* classOrImplOrFuncList → classOrImplOrFunc classOrImplOrFuncList | ε */
static AstNode *classOrImplOrFuncList(void)
{
    if (lookahead == T_CLASS || lookahead == T_IMPLEMENT || lookahead == T_FUNC || lookahead == T_CONSTRUCT)
    {
        deriv("classOrImplOrFuncList → classOrImplOrFunc classOrImplOrFuncList");
        AstNode *node = classOrImplOrFunc();
        node->sibling = classOrImplOrFuncList();
        return node;
    }
    else
    {
        deriv("classOrImplOrFuncList → ε");
        return NULL;
    }
}
/* classOrImplOrFunc → classDecl | implDef | funcDef */
static AstNode *classOrImplOrFunc(void)
{
    if (lookahead == T_CLASS)
    {
        deriv("classOrImplOrFunc → classDecl");
        return classDecl();
    }
    else if (lookahead == T_IMPLEMENT)
    {
        deriv("classOrImplOrFunc → implDef");
        return implDef();
    }
    else
    {
        deriv("classOrImplOrFunc → funcDef");
        return funcDef();
    }
}
/* classDecl → class id isaIdSection { memberDeclList } ; */
static AstNode *classDecl(void)
{
    deriv("classDecl → class id isaIdSection { memberDeclList } ;");
    match(T_CLASS);
    TokenInfo id_tok = g_last_tok;
    match(T_ID);
    AstNode *node = createAstNode(AST_CLASS_DECL, id_tok);
    AstNode *isa = isaIdSection();
    addChild(node, isa);
    match(T_LBRACE);
    AstNode *members = memberDeclList();
    addChild(node, members);
    match(T_RBRACE);
    match(T_SEMI);
    return node;
}
/* isaIdSection → isa id idList | ε */
static AstNode *isaIdSection(void)
{
    if (lookahead == T_ISA)
    {
        deriv("isaIdSection → isa id idList");
        match(T_ISA);
        TokenInfo id_tok = g_last_tok;
        match(T_ID);
        AstNode *node = createAstNode(AST_ISA, id_tok);
        AstNode *list = idList();
        addChild(node, list);
        return node;
    }
    else
    {
        deriv("isaIdSection → ε");
        return NULL;
    }
}
/* idList → , id idList | ε */
static AstNode *idList(void)
{
    if (lookahead == T_COMMA)
    {
        deriv("idList → , id idList");
        match(T_COMMA);
        TokenInfo id_tok = g_last_tok;
        match(T_ID);
        AstNode *node = createAstNode(AST_ID_LIST, id_tok);
        node->sibling = idList();
        return node;
    }
    else
    {
        deriv("idList → ε");
        return NULL;
    }
}
/* memberDeclList → visibility memberDecl memberDeclList | ε */
static AstNode *memberDeclList(void)
{
    if (lookahead == T_PUBLIC || lookahead == T_PRIVATE)
    {
        deriv("memberDeclList → visibility memberDecl memberDeclList");
        AstNode *visNode = visibility();
        AstNode *decl = memberDecl();
        
        // Add visibility as first child properly
        if (decl->childCount == 0) {
            addChild(decl, visNode);
        } else {
            // Shift existing children and insert visibility at start
            for (int i = decl->childCount; i > 0; i--) {
                if (i >= decl->childCapacity) {
                    decl->childCapacity *= 2;
                    decl->children = realloc(decl->children, sizeof(AstNode *) * decl->childCapacity);
                }
                decl->children[i] = decl->children[i-1];
            }
            decl->children[0] = visNode;
            decl->childCount++;
        }
        
        decl->sibling = memberDeclList();
        return decl;
    }
    else
    {
        deriv("memberDeclList → ε");
        return NULL;
    }
}
/* visibility → public | private */
static AstNode *visibility(void)
{
    AstNode *node = createAstNode(AST_VISIBILITY, g_last_tok);
    if (lookahead == T_PUBLIC)
    {
        deriv("visibility → public");
        node->tok.type = T_PUBLIC;
        match(T_PUBLIC);
    }
    else
    {
        deriv("visibility → private");
        node->tok.type = T_PRIVATE;
        match(T_PRIVATE);
    }
    return node;
}
/* memberDecl → attributeDecl ; | funcDecl ; | funcDef */
static AstNode *memberDecl(void)
{
    if (lookahead == T_ATTRIBUTE)
    {
        deriv("memberDecl → attributeDecl ;");
        AstNode *node = attributeDecl();
        match(T_SEMI);
        return node;
    }
    else if (lookahead == T_FUNC || lookahead == T_CONSTRUCT)
    {
        // Need to look ahead to see if head or def
        // For simplicity, assume funcDecl is head ; , funcDef is body
        deriv("memberDecl → funcDecl ;");
        AstNode *node = funcDecl();
        match(T_SEMI);
        return node;
    }
    else
    {
        // deriv("memberDecl → funcDef");
        // return funcDef();
        return NULL; // Unreachable
    }
}
/* attributeDecl → attribute id : type arraySizeList */
static AstNode *attributeDecl(void)
{
    deriv("attributeDecl → attribute id : type arraySizeList");
    match(T_ATTRIBUTE);
    TokenInfo id_tok = g_last_tok;
    match(T_ID);
    match(T_COLON);
    AstNode *node = createAstNode(AST_ATTRIBUTE_DECL, id_tok);
    AstNode *type = typeNT();
    addChild(node, type);
    AstNode *sizes = arraySizeList();
    addChild(node, sizes);
    return node;
}
/* funcDecl → funcHead */
static AstNode *funcDecl(void)
{
    deriv("funcDecl → funcHead");
    AstNode *node = createAstNode(AST_FUNC_DECL, g_last_tok);
    AstNode *child = funcHead();
    addChild(node, child);
    return node;
}
/* funcHead → func id ( fParams ) returnType | construct ( fParams ) */
static AstNode *funcHead(void)
{
    AstNode *node = createAstNode(AST_FUNC_HEAD, g_last_tok);
    if (lookahead == T_FUNC)
    {
        deriv("funcHead → func id ( fParams ) returnType");
        match(T_FUNC);
        TokenInfo id_tok = g_last_tok;
        match(T_ID);
        node->tok = id_tok;
        match(T_LPAREN);
        AstNode *params = fParams();
        addChild(node, params);
        match(T_RPAREN);
        AstNode *ret = returnType();
        addChild(node, ret);
    }
    else
    {
        deriv("funcHead → constructor ( fParams )");
        match(T_CONSTRUCT);
        node->tok.type = T_CONSTRUCT;
        match(T_LPAREN);
        AstNode *params = fParams();
        if(params != NULL){
            addChild(node, params);
        }
        match(T_RPAREN);
    }
    return node;
}
/* returnType → => type | ε */
static AstNode *returnType(void)
{
    if (lookahead == T_ARROW)
    {
        deriv("returnType → => type");
        match(T_ARROW);
        return typeNT();
    }
    else
    {
        deriv("returnType → ε");
        // Create a synthetic token for void type
        TokenInfo voidTok = {0};
        voidTok.type = T_VOID_T;
        strncpy(voidTok.lexeme, "void", sizeof(voidTok.lexeme) - 1);
        voidTok.line = g_last_tok.line;
        voidTok.col = g_last_tok.col;
        
        AstNode *node = createAstNode(AST_TYPE, voidTok);
        node->type = createType(TYPE_VOID, NULL, NULL, 0);
        return node;
    }
}
/* implDef → implement id { funcDefList } */
static AstNode *implDef(void)
{
    deriv("implDef → implement id { funcDefList }");
    match(T_IMPLEMENT);
    TokenInfo id_tok = g_last_tok;
    match(T_ID);
    AstNode *node = createAstNode(AST_IMPL_DEF, id_tok);
    match(T_LBRACE);
    AstNode *defs = funcDefList();
    addChild(node, defs);
    match(T_RBRACE);
    // match(T_SEMI);
    return node;
}
/* funcDefList → funcDef funcDefList | ε */
static AstNode *funcDefList(void)
{
    if (lookahead == T_FUNC || lookahead == T_CONSTRUCT)
    {
        deriv("funcDefList → funcDef funcDefList");
        AstNode *node = funcDef();
        node->sibling = funcDefList();
        return node;
    }
    else
    {
        deriv("funcDefList → ε");
        return NULL;
    }
}
/* funcDef → funcHead funcBody */
static AstNode *funcDef(void)
{
    deriv("funcDef → funcHead funcBody");
    AstNode *node = createAstNode(AST_FUNC_DEF, g_last_tok);
    AstNode *head = funcHead();
    addChild(node, head);
    AstNode *body = funcBody();
    addChild(node, body);
    return node;
}
/* funcBody → { varDeclOrStmtList } */
static AstNode *funcBody(void)
{
    deriv("funcBody → { varDeclOrStmtList }");
    match(T_LBRACE);
    AstNode *node = varDeclOrStmtList();
    match(T_RBRACE);
    // match(T_SEMI);
    return node;
}
/* varDeclOrStmtList → varDeclOrStmt varDeclOrStmtList | ε */
static AstNode *varDeclOrStmtList(void)
{
    // Assume starts with local or stmt starters
    if (lookahead == T_LOCAL || lookahead == T_ID || lookahead == T_SELF || lookahead == T_IF || lookahead == T_WHILE || lookahead == T_RETURN || lookahead == T_READ || lookahead == T_WRITE)
    {
        deriv("varDeclOrStmtList → varDeclOrStmt varDeclOrStmtList");
        AstNode *node = varDeclOrStmt();
        node->sibling = varDeclOrStmtList();
        return node;
    }
    else
    {
        deriv("varDeclOrStmtList → ε");
        return NULL;
    }
}
/* varDeclOrStmt → localVarDecl | statement */
static AstNode *varDeclOrStmt(void)
{
    if (lookahead == T_LOCAL)
    {
        deriv("varDeclOrStmt → localVarDecl");
        return localVarDecl();
    }
    else
    {
        deriv("varDeclOrStmt → statement");
        return statement();
    }
}
/* localVarDecl → local varDecl ; */
static AstNode *localVarDecl(void)
{
    deriv("localVarDecl → local varDecl ;");
    match(T_LOCAL);
    AstNode *node = varDecl();
    match(T_SEMI);
    return node;
}
/* varDecl → id : type arraySizeList */
static AstNode *varDecl(void)
{
    deriv("varDecl → id : type arraySizeList");
    TokenInfo id_tok = g_last_tok;
    match(T_ID);
    match(T_COLON);
    AstNode *node = createAstNode(AST_VAR_DECL, id_tok);
    AstNode *type = typeNT();
    addChild(node, type);
    AstNode *sizes = arraySizeList();
    addChild(node, sizes);
    return node;
}
/* arraySizeList → arraySize arraySizeList | ε */
static AstNode *arraySizeList(void)
{
    if (lookahead == T_LBRACK)
    {
        deriv("arraySizeList → arraySize arraySizeList");
        AstNode *node = arraySize();
        node->sibling = arraySizeList();
        return node;
    }
    else
    {
        deriv("arraySizeList → ε");
        return NULL;
    }
}
/* arraySize → [ intLit ] | [ ] */
static AstNode *arraySize(void)
{
    deriv("arraySize → [ intLit ] | [ ]");
    match(T_LBRACK);
    AstNode *node = createAstNode(AST_ARRAY_SIZE, g_last_tok);
    if (lookahead == T_INTLIT)
    {
        TokenInfo lit = g_last_tok;
        match(T_INTLIT);
        addChild(node, createAstNode(AST_PRIMARY, lit));
    }
    match(T_RBRACK);
    return node;
}
/* type → integer | float | id | void */
static AstNode *typeNT(void)
{
    AstNode *node = createAstNode(AST_TYPE, g_last_tok);
    TypeKind kind;
    char *className = NULL;
    if (lookahead == T_INTEGER_T)
    {
        deriv("type → integer");
        match(T_INTEGER_T);
        kind = TYPE_INT;
    }
    else if (lookahead == T_FLOAT_T)
    {
        deriv("type → float");
        match(T_FLOAT_T);
        kind = TYPE_FLOAT;
    }
    else if (lookahead == T_ID)
    {
        deriv("type → id");
        className = strdup(g_last_tok.lexeme);
        match(T_ID);
        kind = TYPE_CLASS;
    }
    else
    {
        deriv("type → void");
        match(T_VOID_T);
        kind = TYPE_VOID;
    }
    node->type = createType(kind, className, NULL, 0);
    return node;
}
/* statement → simpleStmt ; | statBlock | if expr then statement else statement | while expr statement */
static AstNode *statement(void)
{
    AstNode *node;
    AstNode *nodeThen;
    AstNode *nodeElse;
    if (lookahead == T_LBRACE)
    {
        deriv("statement → statBlock");
        return statBlock();
    }
    else if (lookahead == T_IF)
    {
        deriv("statement → if expr then statement else statement");
        match(T_IF);
        node = createAstNode(AST_IF_STMT, g_last_tok);
        AstNode *cond = expr();
        addChild(node, cond);
        match(T_THEN);
        nodeThen = createAstNode(AST_THEN, g_last_tok);
        AstNode *thenStmt = statement();
        addChild(nodeThen, thenStmt);
        addChild(node, nodeThen);
        match(T_ELSE);
        nodeElse = createAstNode(AST_ELSE, g_last_tok);
        AstNode *elseStmt = statement();
        addChild(nodeElse, elseStmt);
        addChild(node, nodeElse);
        return node;
    }
    else if (lookahead == T_WHILE)
    {
        deriv("statement → while expr statement");
        match(T_WHILE);
        node = createAstNode(AST_WHILE_STMT, g_last_tok);
        AstNode *cond = expr();
        addChild(node, cond);
        AstNode *block = createAstNode(AST_BLOCK, g_last_tok);
        AstNode *body = statement();
        addChild(block, body);
        addChild(node, block);
        return node;
    }
    else
    {
        deriv("statement → simpleStmt ;");
        node = simpleStmt();
        match(T_SEMI);
        return node;
    }
}
/* simpleStmt → assignOrCall | return expr | read variable | write expr */
static AstNode *simpleStmt(void)
{
    if (lookahead == T_RETURN)
    {
        deriv("simpleStmt → return expr");
        match(T_RETURN);
        AstNode *node = createAstNode(AST_RETURN_STMT, g_last_tok);
        AstNode *e = expr();
        addChild(node, e);
        return node;
    }
    else if (lookahead == T_READ)
    {
        deriv("simpleStmt → read variable");
        match(T_READ);
        AstNode *node = createAstNode(AST_READ_STMT, g_last_tok);
        AstNode *var = variable();
        addChild(node, var);
        return node;
    }
    else if (lookahead == T_WRITE)
    {
        deriv("simpleStmt → write expr");
        match(T_WRITE);
        AstNode *node = createAstNode(AST_WRITE_STMT, g_last_tok);
        AstNode *e = expr();
        addChild(node, e);
        return node;
    }
    else
    {
        deriv("simpleStmt → assignOrCall");
        return assignOrCall();
    }
}

/* assignOrCall → id afterId | self afterId */
static AstNode *assignOrCall(void)
{
    AstNode *firstNode;
    
    if (lookahead == T_ID)
    {
        deriv("assignOrCall → id afterId");
        TokenInfo id_tok = g_last_tok;
        match(T_ID);
        firstNode = createAstNode(AST_ID, id_tok);
    }
    else if (lookahead == T_SELF)
    {
        deriv("assignOrCall → self afterId");
        TokenInfo self_tok = g_last_tok;
        match(T_SELF);
        firstNode = createAstNode(AST_SELF, self_tok);
    }
    else
    {
        syntax_error("expected 'id' or 'self'");
        return NULL;
    }
    
    AstNode *after = afterId(firstNode);
    return after;
}

/* afterId → idnestList := expr | ( aParams ) idnestList */
static AstNode *afterId(AstNode *firstId)
{
    if (lookahead == T_LPAREN)
    {
        deriv("afterId → ( aParams ) idnestList");
        match(T_LPAREN);
        AstNode *params = aParams();
        match(T_RPAREN);
        AstNode *nest = idnestList();
        
        // This is a function call
        AstNode *varNode = createAstNode(AST_F_CALL, firstId->tok);
        firstId->sibling = nest;
        addChild(varNode, firstId);
        addChild(varNode, params);
        return varNode;
    }
    else
    {
        deriv("afterId → idnestList := expr");
        AstNode *nest = idnestList();

        // Save the assign token BEFORE matching
        TokenInfo assignTok = g_last_tok;
        match(T_ASSIGN);
        
        AstNode *assignNode = createAstNode(AST_ASSIGN, assignTok);
        
        // Build the left side variable
        AstNode *varNode = createAstNode(AST_VARIABLE, firstId->tok);
        firstId->sibling = nest;
        addChild(varNode, firstId);
        addChild(assignNode, varNode);
        
        // Right side: the expression
        AstNode *e = expr();
        addChild(assignNode, e);
        
        return assignNode;
    }
}

/* statBlock → { statementList } */
static AstNode *statBlock(void)
{
    deriv("statBlock → { statementList }");
    match(T_LBRACE);
    AstNode *node = statementList();
    match(T_RBRACE);
    return node;
}
/* statementList → statement statementList | ε */
static AstNode *statementList(void)
{
    if (lookahead == T_ID || lookahead == T_SELF || lookahead == T_IF || lookahead == T_WHILE || lookahead == T_RETURN || lookahead == T_READ || lookahead == T_WRITE || lookahead == T_LBRACE)
    {
        deriv("statementList → statement statementList");
        AstNode *node = statement();
        node->sibling = statementList();
        return node;
    }
    else
    {
        deriv("statementList → ε");
        return NULL;
    }
}
/* expr → arithExpr expr_prime */
static AstNode *expr(void)
{
    deriv("expr → arithExpr expr_prime");
    AstNode *arith = arithExpr();
    AstNode *prime = expr_prime();
    if (prime)
    {
        // Insert left operand at the beginning
        for (int i = prime->childCount; i > 0; i--) {
            if (i >= prime->childCapacity) {
                prime->childCapacity *= 2;
                prime->children = realloc(prime->children, sizeof(AstNode*) * prime->childCapacity);
            }
            prime->children[i] = prime->children[i-1];
        }
        prime->children[0] = arith;
        prime->childCount++;
        return prime;
    }
    return arith;
}
/* expr_prime → relop arithExpr expr_prime | ε */
static AstNode *expr_prime(void)
{
    if (is_relop(lookahead))
    {
        deriv("expr_prime → relop arithExpr expr_prime");
        TokenInfo op_tok = g_last_tok;
        int op = lookahead;
        advance();
        AstNode *node = createAstNode(AST_BINOP, op_tok);
        node->op = op;
        AstNode *arith = arithExpr();
        addChild(node, arith);  // This is the right operand
        AstNode *prime = expr_prime();
        if (prime)
            addChild(node, prime);
        return node;
    }
    else
    {
        deriv("expr_prime → ε");
        return NULL;
    }
}
/* arithExpr → term arithExpr_prime */
static AstNode *arithExpr(void)
{
    deriv("arithExpr → term arithExpr_prime");
    AstNode *term_node = term();
    AstNode *prime = arithExpr_prime();
    if (prime)
    {
        // Insert left operand at the beginning by shifting existing children
        for (int i = prime->childCount; i > 0; i--) {
            if (i >= prime->childCapacity) {
                prime->childCapacity *= 2;
                prime->children = realloc(prime->children, sizeof(AstNode*) * prime->childCapacity);
            }
            prime->children[i] = prime->children[i-1];
        }
        prime->children[0] = term_node;
        prime->childCount++;
        return prime;
    }
    return term_node;
}
/* arithExpr_prime → addop term arithExpr_prime | ε */
static AstNode *arithExpr_prime(void)
{
    if (is_addop(lookahead))
    {
        deriv("arithExpr_prime → addop term arithExpr_prime");
        TokenInfo op_tok = g_last_tok;
        int op = lookahead;
        advance();
        AstNode *node = createAstNode(AST_BINOP, op_tok);
        node->op = op;
        AstNode *term_node = term();
        addChild(node, term_node);
        AstNode *prime = arithExpr_prime();
        if (prime)
            addChild(node, prime);
        return node;
    }
    else
    {
        deriv("arithExpr_prime → ε");
        return NULL;
    }
}
/* term → factor term_prime */
static AstNode *term(void)
{
    deriv("term → factor term_prime");
    AstNode *factor_node = factor();
    AstNode *prime = term_prime();
    if (prime)
    {
        // Insert left operand at the beginning by shifting existing children
        for (int i = prime->childCount; i > 0; i--) {
            if (i >= prime->childCapacity) {
                prime->childCapacity *= 2;
                prime->children = realloc(prime->children, sizeof(AstNode*) * prime->childCapacity);
            }
            prime->children[i] = prime->children[i-1];
        }
        prime->children[0] = factor_node;
        prime->childCount++;
        return prime;
    }
    return factor_node;
}
/* term_prime → mulop factor term_prime | ε */
static AstNode *term_prime(void)
{
    if (is_mulop(lookahead))
    {
        deriv("term_prime → mulop factor term_prime");
        TokenInfo op_tok = g_last_tok;
        int op = lookahead;
        advance();
        AstNode *node = createAstNode(AST_BINOP, op_tok);
        node->op = op;
        AstNode *factor_node = factor();
        addChild(node, factor_node);
        AstNode *prime = term_prime();
        if (prime)
            addChild(node, prime);
        return node;
    }
    else
    {
        deriv("term_prime → ε");
        return NULL;
    }
}
/* factor → sign primary */
static AstNode *factor(void)
{
    deriv("factor → sign primary");
    AstNode *s = sign();
    AstNode *p = primary();
    if (s)
    {
        AstNode *node = createAstNode(AST_UNOP, s->tok);
        node->op = s->tok.type;
        addChild(node, p);
        return node;
    }
    return p;
}
/* sign → + | - | not | ε */
static AstNode *sign(void)
{
    if (lookahead == T_PLUS || lookahead == T_MINUS || lookahead == T_NOT)
    {
        deriv("sign → + | - | not");
        AstNode *node = createAstNode(AST_SIGN, g_last_tok);
        advance();
        return node;
    }
    else
    {
        deriv("sign → ε");
        return NULL;
    }
}
/* primary → intLit | floatLit | ( expr ) primaryTail | variable primaryTail */
static AstNode *primary(void)
{
    AstNode *node;
    if (lookahead == T_INTLIT)
    {
        deriv("primary → intLit");
        TokenInfo lit = g_last_tok;
        match(T_INTLIT);
        node = createAstNode(AST_INTLIT, lit);
        node->type = createType(TYPE_INT, NULL, NULL, 0);
    }
    else if (lookahead == T_FLOATLIT)
    {
        deriv("primary → floatLit");
        TokenInfo lit = g_last_tok;
        match(T_FLOATLIT);
        node = createAstNode(AST_FLOATLIT, lit);
        node->type = createType(TYPE_FLOAT, NULL, NULL, 0);
    }
    else if (lookahead == T_LPAREN)
    {
        deriv("primary → ( expr ) primaryTail");
        match(T_LPAREN);
        node = expr();
        match(T_RPAREN);
        AstNode *tail = primaryTail();
        if (tail)
            addChild(node, tail);
    }
    else
    {
        deriv("primary → variable primaryTail");
        node = variable();
        AstNode *tail = primaryTail();
        if (tail)
            addChild(node, tail);
    }
    return node;
}
/* primaryTail → . idnest idnestList | ε */
static AstNode *primaryTail(void)
{
    if (lookahead == T_DOT)
    {
        deriv("primaryTail → . idnest idnestList");
        match(T_DOT);
        AstNode *nest = idnest();
        nest->sibling = idnestList();
        return nest;
    }
    else
    {
        deriv("primaryTail → ε");
        return NULL;
    }
}
/* variable → idOrSelf idnestList */
static AstNode *variable(void)
{
    deriv("variable → idOrSelf idnestList");
    AstNode *idself = idOrSelf();
    AstNode *list = idnestList();
    
    // Create a VARIABLE node to wrap the chain
    AstNode *varNode = createAstNode(AST_VARIABLE, idself->tok);
    
    // Add idself as first child
    addChild(varNode, idself);
    
    // Add all items in the list as siblings of idself
    if (list) {
        idself->sibling = list;
    }
    
    return varNode;
}

/* idnestList → idnest idnestList | ε */
static AstNode *idnestList(void)
{
    if (lookahead == T_DOT)
    {
        deriv("idnestList → idnest idnestList");
        match(T_DOT);
        AstNode *node = idnest();
        node->sibling = idnestList();
        return node;
    }
    else
    {
        deriv("idnestList → ε");
        return NULL;
    }
}

/* idnest → idOrSelf idnestDot */
static AstNode *idnest(void)
{
    deriv("idnest → idOrSelf idnestDot");
    AstNode *idself = idOrSelf();
    AstNode *dot = idnestDot();
    
    // Only add as child if dot is not NULL
    if (dot) {
        addChild(idself, dot);
    }
    
    return idself;
}

/* idnestDot → indiceList . | ( aParams ) . | ε */
static AstNode *idnestDot(void)
{
    if (lookahead == T_LBRACK)
    {
        deriv("idnestDot → indiceList [.]");
        AstNode *indices = indiceList();
        if (lookahead == T_DOT) {
            match(T_DOT);
        }
        return indices;
    }
    else if (lookahead == T_LPAREN)
    {
        deriv("idnestDot → ( aParams ) [.]");
        match(T_LPAREN);
        AstNode *params = aParams();
        match(T_RPAREN);
        if (lookahead == T_DOT) {
            match(T_DOT);
        }
        return params;
    }
    else
    {
        deriv("idnestDot → ε");
        return NULL;
    }
}

/* idOrSelf → id | self */
static AstNode *idOrSelf(void)
{
    AstNode *node = NULL;
    if (lookahead == T_SELF)
    {
        deriv("idOrSelf → self");
        TokenInfo tok = g_last_tok;  // Capture BEFORE match
        match(T_SELF);
        node = createAstNode(AST_SELF, tok);
    }
    else if (lookahead == T_ID)
    {
        deriv("idOrSelf → id");
        TokenInfo tok = g_last_tok;  // Capture BEFORE match
        match(T_ID);
        node = createAstNode(AST_ID, tok);
    }
    return node;
}
/* indiceList → indice indiceList | ε */
static AstNode *indiceList(void)
{
    if (lookahead == T_LBRACK)
    {
        deriv("indiceList → indice indiceList");
        AstNode *node = indice();
        node->sibling = indiceList();
        return node;
    }
    else
    {
        deriv("indiceList → ε");
        return NULL;
    }
}
/* indice → [ arithExpr ] */
static AstNode *indice(void)
{
    deriv("indice → [ arithExpr ]");
    match(T_LBRACK);
    AstNode *node = createAstNode(AST_INDICE, g_last_tok);
    AstNode *expr = arithExpr();
    addChild(node, expr);
    match(T_RBRACK);
    return node;
}
/* aParams → expr aParamsTailList | ε */
static AstNode *aParams(void)
{
    AstNode *node;
    AstNode *param;
    if (lookahead == T_ID || lookahead == T_SELF || lookahead == T_LPAREN || lookahead == T_INTLIT || lookahead == T_FLOATLIT || lookahead == T_PLUS || lookahead == T_MINUS || lookahead == T_NOT)
    {
        param = createAstNode(AST_A_PARAMS, g_last_tok);
        deriv("aParams → expr aParamsTailList");
        node = expr();
        addChild(param, node);
        param->sibling = aParamsTailList();
        return param;
    }
    else
    {
        deriv("aParams → ε");
        node = NULL;
        return node;
    }
}
/* aParamsTailList → aParamsTail aParamsTailList | ε */
static AstNode *aParamsTailList(void)
{
    if (lookahead == T_COMMA)
    {
        deriv("aParamsTailList → aParamsTail aParamsTailList");
        AstNode *node = aParamsTail();
        node->sibling = aParamsTailList();
        return node;
    }
    else
    {
        deriv("aParamsTailList → ε");
        return NULL;
    }
}
/* aParamsTail → , expr */
static AstNode *aParamsTail(void)
{
    deriv("aParamsTail → , expr");
    match(T_COMMA);
    AstNode *param = createAstNode(AST_A_PARAMS, g_last_tok);
    AstNode *node = expr();
    addChild(param, node);
    return param;
}
/* fParams → id : type arraySizeList fParamsTailList | ε */
static AstNode *fParams(void)
{
    if (lookahead == T_ID)
    {
        deriv("fParams → id : type arraySizeList fParamsTailList");
        TokenInfo id_tok = g_last_tok;
        match(T_ID);
        match(T_COLON);
        AstNode *node = createAstNode(AST_F_PARAMS, id_tok);
        AstNode *type = typeNT();
        addChild(node, type);
        AstNode *sizes = arraySizeList();
        addChild(node, sizes);
        node->sibling = fParamsTailList();
        return node;
    }
    else
    {
        deriv("fParams → ε");
        return NULL;
    }
}
/* fParamsTailList → fParamsTail fParamsTailList | ε */
static AstNode *fParamsTailList(void)
{
    if (lookahead == T_COMMA)
    {
        deriv("fParamsTailList → fParamsTail fParamsTailList");
        AstNode *node = fParamsTail();
        node->sibling = fParamsTailList();
        return node;
    }
    else
    {
        deriv("fParamsTailList → ε");
        return NULL;
    }
}
/* fParamsTail → , id : type arraySizeList */
static AstNode *fParamsTail(void)
{
    deriv("fParamsTail → , id : type arraySizeList");
    match(T_COMMA);
    TokenInfo id_tok = g_last_tok;
    match(T_ID);
    match(T_COLON);
    AstNode *node = createAstNode(AST_F_PARAMS, id_tok);
    AstNode *type = typeNT();
    addChild(node, type);
    AstNode *sizes = arraySizeList();
    addChild(node, sizes);
    return node;
}

// Recursive function to print the AST as a tree structure
static void printAstTree(AstNode *node, int depth, const char *prefix, bool isLast) {
    if (!node) return;

    // Print the tree structure with proper connectors
    printf("%s", prefix);
    printf("%s", isLast ? "└── " : "├── ");
    printf("%s (%s)\n", kind_name(node->kind), node->tok.lexeme);

    deriv_ast("%s%s%s (%s)", prefix, isLast ? "└── " : "├── ", kind_name(node->kind), node->tok.lexeme);

    // Build the prefix for children
    char childPrefix[256];
    snprintf(childPrefix, sizeof(childPrefix), "%s%s", prefix, isLast ? "    " : "|   ");
    deriv_ast("%s", childPrefix);

    // Print all direct children (they don't have siblings at this level)
    for (int i = 0; i < node->childCount; i++) {
        if (node->children[i]) {
            // Check if this child has siblings to determine if it's truly last
            bool hasMoreChildren = (i < node->childCount - 1);
            bool childHasSiblings = (node->children[i]->sibling != NULL);
            bool isLastChild = !hasMoreChildren && !childHasSiblings;
            
            printAstTree(node->children[i], depth + 1, childPrefix, isLastChild);
            
            // Print siblings of this child at same level
            AstNode *sibling = node->children[i]->sibling;
            while (sibling) {
                AstNode *nextSib = sibling->sibling;
                bool isLastSib = !hasMoreChildren && (nextSib == NULL);
                printAstTree(sibling, depth + 1, childPrefix, isLastSib);
                sibling = nextSib;
            }
        }
    }
}

// Wrapper function to start printing from root
void printAst(AstNode *root) {
    if (!root) {
        printf("(empty tree)\n");
        deriv_ast("AST is empty.");
        return;
    }
    
    // Print root and its siblings
    AstNode *current = root;
    while (current) {
        AstNode *next = current->sibling;
        printAstTree(current, 0, "", next == NULL);
        current = next;
    }
}

void print_global_symbol_table(void) {
    if (globalSymTab) {
        printf("\n===== Global Symbol Table =====\n");
        // printSymTable(globalSymTab, 0, stdout);
        outputSymbolTable(globalSymTab, stdout, 0);
    }
}

/* -------------- entry point -------------- */
int parse(FILE *in, const char *derivation_out_path, const char *ast_out, const char *code_out, const char *semantic_out, const char *symbol_out)
{
    scanner_set_input(in);

    g_deriv = fopen(derivation_out_path ? derivation_out_path : "out/derivation.txt", "w");
    sem_err = fopen(semantic_out ? semantic_out : "out/semantic_errors.txt", "w");
    ast_logs = fopen(ast_out ? ast_out : "out/ast_traversal.txt", "w"); // shared pointer

    if (!g_deriv){
        fprintf(stderr, "Could not open derivation output file.\n");
        return 1;
    }
    
    if (!sem_err){
        fprintf(stderr, "Could not open semantic errors file.\n");
        return 1;
    }

    if (!ast_logs){
        fprintf(stderr, "Could not open AST traversal log file.\n");
        return 1;
    }
    
    parse_error_count = 0;
    semantic_error_count = 0;
    at_eof = 0;

    printf("\n===== Starting parsing =====\n");
    advance(); /* prime lookahead */
    AstNode *ast = prog();
    g_ast_root = ast;  /* Store for code generation */
    fclose(g_deriv);

    if (lookahead != T_EOF_TOKEN){
        syntax_error("extra tokens after end of program");
    }
    
    if (ast) {

        printf("Parsing completed with %d syntax errors.\n", parse_error_count);
        
        // Print the symbol table    
        print_symbol_table();

        printf("\n===== Abstract Syntax Tree =====\n\n");
        deriv_ast("\n========================================\n          ABSTRACT SYNTAX TREE\n========================================");

        printAst(ast);

        if (parse_error_count == 0){
            printf("\n===== Starting semantic analysis =====\n\n");
            
            // Perform semantic analysis
            int semantic_errors = performSemanticAnalysis(ast, symbol_out ? symbol_out : "out/symbol_table.txt", semantic_out ? semantic_out : "out/semantic_errors.txt");
            semantic_error_count = semantic_errors;
            
            // Print the symbol table after semantic analysis
            print_global_symbol_table();

            if (semantic_errors == 0) {
                printf("Semantic analysis completed successfully.\n");
                
                // Only proceed to code generation if semantic analysis passed
                printf("\n===== Starting code generation =====\n\n");
                
                int codegen_errors = generateCode(ast, code_out ? code_out : "out/generated_code.txt");
                
                if (codegen_errors == 0) {
                    printf("Code generation completed successfully.\n");
                } else {
                    printf("Code generation completed with %d errors.\n", codegen_errors);
                    semantic_error_count += codegen_errors;  /* Add to total error count */
                }
            } else {
                printf("Semantic analysis completed with %d errors.\n", semantic_errors);
                printf("Skipping code generation due to semantic errors.\n");
            }

        } else {
            printf("Skipping semantic analysis and code generation due to syntax errors.\n");
        }

        printf("\nStarting cleanup...\n");
        fflush(stdout);
        
        // Safer AST destruction - temporarily disabled to test
        printf("Skipping AST destruction to avoid crash...\n");
        fflush(stdout);
        
        // TODO: Fix AST destruction memory issues
        // destroyAst(ast);
        
        printf("AST cleanup skipped successfully.\n");
        fflush(stdout);

    } else {
        printf("No AST generated due to syntax errors.\n");
    }

    printf("Closing files...\n");
    fflush(stdout);
    
    if (sem_err) {
        fclose(sem_err);
        sem_err = NULL;
    }
    if (ast_logs) {
        fclose(ast_logs);
        ast_logs = NULL;
    }

    printf("Cleanup completed successfully.\n");
    fflush(stdout);

    return (parse_error_count + semantic_error_count);
}