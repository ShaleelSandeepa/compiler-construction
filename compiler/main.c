#include <stdio.h>
#include <stdlib.h>
#include "parser.h"
#include "codegen.h"

int main(int argc, char **argv)
{
    const char *inpath = (argc > 1) ? argv[1] : NULL;
    const char *code_out = (argc > 2) ? argv[2] : "out/generated_code.txt";
    const char *ast_out = (argc > 3) ? argv[3] : "out/ast_traversal.txt";
    const char *derivation_out = (argc > 4) ? argv[4] : "out/derivation.txt";
    const char *semantic_out = (argc > 5) ? argv[5] : "out/semantic_errors.txt";
    const char *symbol_out = (argc > 6) ? argv[6] : "out/symbol_table.txt";

    FILE *in = stdin;
    if (inpath)
    {
        in = fopen(inpath, "r");
        if (!in)
        {
            perror("open input");
            return 2;
        }
    }
    int rc = parse(in, derivation_out, ast_out, code_out, semantic_out, symbol_out);
    if (inpath)
        fclose(in);

    if (rc == 0){
        fprintf(stdout, "\nCompilation finished successfully!\n");
        fprintf(stdout, "Derivation written to %s\n", derivation_out);
        fprintf(stdout, "AST traversal log written to %s\n", ast_out);
        fprintf(stdout, "Generated code written to %s\n", code_out);
        fprintf(stdout, "Semantic errors written to %s\n", semantic_out);
        fprintf(stdout, "Symbol table written to %s\n", symbol_out);
        return 0;
    } else {
        fprintf(stdout, "\nCompilation finished with %d total error(s).\nSee %s for derivation.\n",
                rc, derivation_out);
        return 1;
    }
}