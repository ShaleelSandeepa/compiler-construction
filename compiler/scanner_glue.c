#include <stdio.h>
#include "tokens.h"

/* Flex prototypes */
void yyrestart(FILE* file);

void scanner_set_input(FILE* f){
  yyrestart(f);
}
