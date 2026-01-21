#include "syntax_tree.h"
#include "syntax.tab.h"
#include "symbol_table.h"

extern syntax_node_t *root;

extern int yylineno;
extern int yyparse();
extern void yyrestart(FILE *);

unsigned err_flex = false;
unsigned err_bison = false;
unsigned err_sematic = false;
bool vis[4096] = {0};

int main(int argc, char *argv[]) {
  if (argc <= 1) {
    yyparse();
    return EXIT_FAILURE;
  }
  FILE *file = fopen(argv[1], "r");
  if (!file) {
    return EXIT_FAILURE;
  }
  yyrestart(file);
  yyparse();
  
  if (!err_flex && !err_bison) {
    Program(root);
  }
  
  fclose(file);
  syntax_free(root);
  return EXIT_SUCCESS;
}
