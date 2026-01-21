#include "syntax_tree.h"
#include "translate.h"
#include "syntax.tab.h"

extern syntax_node_t *root;

extern int yylineno;
extern int yyparse();
extern void yyrestart(FILE *);

unsigned err_flex = false;
unsigned err_bison = false;
unsigned err_sematic = false;
bool vis[4096] = {0};

int main(int argc, char *argv[]) {
  if (argc < 2 || argc > 3) {
    yyparse();
    return EXIT_FAILURE;
  }
  FILE *r_file = fopen(argv[1], "r");
  FILE *o_file = argc == 3 ? fopen(argv[2], "w") : stdout;
  if (!r_file) {
    return EXIT_FAILURE;
  }
  if (!o_file) {
    return EXIT_FAILURE;
  }
  yyrestart(r_file);
  yyparse();
  translate_Program(o_file, root);

  free(r_file);
  if (o_file != stdout) {
    free(o_file);
  }
  syntax_free(root);
  return EXIT_SUCCESS;
}
