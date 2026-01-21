#ifndef __OPERAND_H__
#define __OPERAND_H__

#include <stdbool.h>

typedef enum varkind {
  VARKIND_CONSTANT,
  VARKIND_VARIABLE,
  VARKIND_ADDRESS,
  VARKIND_ARRADDRESS,
  VARKIND_ARRAY,
} varkind_t;

typedef struct operand operand_t;
struct operand {
  varkind_t kind;
  char *name;
  int size;
};

typedef struct operands operands_t;
struct operands {
  operand_t operand;
  operands_t *next, *prev;
};

typedef struct intercode intercode_t;
struct intercode {
  enum {
    IC_BINOP,
    IC_ASSIGN,
    IC_LABEL, IC_FUNCTION, IC_GOTO, IC_LITERAL,
    IC_ARG, IC_PARAM, IC_READ, IC_WRITE, IC_RETURN,
    IC_IF_GOTO,
    IC_ALLOC,
    IC_CALL,
  } kind;
  union {
    struct { operand_t result, op1, op2; char *op; } binop;
    struct { operand_t left, right; } assign;
    struct { char *name; } with_name;
    struct { operand_t operand; } with_operand;
    struct { char *name; int size; } alloc;
    struct { operand_t left, right; char *op, *label; } if_goto;
    struct { operand_t operand; char *func_name; } call;
  } operation;
};

typedef struct _intercodes intercodes_t;
struct _intercodes {
  intercode_t code;
  intercodes_t *next, *prev;
};

#endif // __OPERAND_H__