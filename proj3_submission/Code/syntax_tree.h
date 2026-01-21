#ifndef __SYNTAX_TREE_H__
#define __SYNTAX_TREE_H__


#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <stdarg.h>


typedef enum {
  TOKEN_INT,
  TOKEN_FLOAT,
  TOKEN_ID,
  TOKEN_TYPE,
  TOKEN_OTHER,
  NOT_TOKEN,
  EXP_INT,
  EXP_FLOAT,
} syntax_type_t;

typedef struct syntax_node {
  int lineno;
  int num_childs;
  syntax_type_t token;
  char *name;
  char *value;

  struct syntax_node *child;
  struct syntax_node *next;
} syntax_node_t;

syntax_node_t *syntax_link(int lineno, char *name, int argc, ...);

syntax_node_t *syntax_create(int lineno, syntax_type_t token_type, char *name, char *value);

void syntax_free(syntax_node_t *node);

void syntax_print(syntax_node_t *node, int tab_size);

#endif // __SYNTAX_TREE_H__
