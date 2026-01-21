#include "syntax_tree.h"


// Syntax Tree

syntax_node_t *syntax_link(int lineno, char *name, int argc, ...) {
  syntax_node_t *node = (syntax_node_t *)malloc(sizeof(syntax_node_t));
  node->lineno = lineno;
  node->token = NOT_TOKEN;
  node->name = (char *)malloc(sizeof(char) * (strlen(name) + 1));
  node->child = NULL;
  node->next = NULL;
  node->num_childs = argc;
  strcpy(node->name, name);

  va_list va_args;
  va_start(va_args, argc);

  syntax_node_t *tmp = va_arg(va_args, syntax_node_t *);
  node->child = tmp;

  for (int i = 1; i < argc; ++i) {
    tmp->next = va_arg(va_args, syntax_node_t *);
    if (tmp->next != NULL) {
      tmp = tmp->next;
    }
  }

  va_end(va_args);
  return node;
}

syntax_node_t *syntax_create(int lineno, syntax_type_t token_type, char *name, char *value) {
  syntax_node_t *node = (syntax_node_t *)malloc(sizeof(syntax_node_t));
  node->lineno = lineno;
  node->token = token_type;
  node->name = (char *)malloc(sizeof(char) * (strlen(name) + 1));
  strcpy(node->name, name);
  node->value = (char *)malloc(sizeof(char) * (strlen(value) + 1));
  strcpy(node->value, value);
  node->child = NULL;
  node->next = NULL;
  node->num_childs = 0;
  return node;
}

void syntax_free(syntax_node_t *node) {
  // if (node == NULL) {
  //   return;
  // }
  // while (node->child != NULL) {
  //   syntax_node_t *p = node->child;
  //   node->child = node->child->next;
  //   syntax_free(p);
  // }
  // free(node->name);
  // node->name = NULL;
  // free(node->value);
  // node->value = NULL;
  // free(node);
  // node = NULL;
}

void syntax_print(syntax_node_t *node, int tab_size) {
  if (node == NULL) {
    return;
  }
  // tab
  for (int i = 0; i < tab_size; ++i) {
    printf("  ");
  }
  printf("%s", node->name);
  if (node->token == TOKEN_TYPE || node->token == TOKEN_ID || node->token == TOKEN_INT) {
    printf(": %s", node->value);
  } else if (node->token == TOKEN_FLOAT) {
    printf(": %lf", atof(node->value));
  } else if (node->token == NOT_TOKEN || node->token == EXP_INT || node->token == EXP_FLOAT) {
    printf(" (%d)",node->lineno);
  }
  puts("");
  syntax_print(node->child, tab_size + 1);
  syntax_print(node->next, tab_size);
}
