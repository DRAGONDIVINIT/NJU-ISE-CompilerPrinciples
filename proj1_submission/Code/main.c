#include <stdio.h>
#include "syntax.tab.h"

extern FILE* yyin;
extern TreeNode* root;
extern void print_tree(TreeNode* root, int indent);
extern void free_tree(TreeNode* root);
extern int lexical_error;
extern int syntax_error;
extern int yyparse(void);

int main (int argc, char** argv){
    if(argc <= 1)return 1;
    FILE* f = fopen(argv[1], "r");
    if(!f){
        perror(argv[1]);
        return 1;
    }

    lexical_error = 0;
    syntax_error = 0;

    yyin = f;
    int result = yyparse();
    if(result == 0 && lexical_error == 0 && syntax_error == 0){
        if(root != NULL){
            print_tree(root, 0);
        }
    }

    if(root!=NULL){
        free_tree(root);
        root = NULL;
    }
    fclose(f);
    return 0;
}