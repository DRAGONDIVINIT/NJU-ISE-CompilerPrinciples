#include "mips32.h"
#include "translate.h"
#include "cache.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool mips32_compile(FILE *fp) {
  cache_t* args_cache = (cache_t*)malloc(sizeof(cache_t));
  args_cache->next = args_cache->prev = NULL;
  cache_t* params_cache = (cache_t*)malloc(sizeof(cache_t));
  params_cache->next = params_cache->prev = NULL;
  
  if (intercodes == NULL) {
    return false;
  }
  
  intercodes_t *cur = intercodes;
  operands_t *vars = var_list;
  
  fprintf(
    fp,
    ".data\n"
    "_prompt: .asciiz \"Enter an integer:\"\n"
    "_ret: .asciiz \"\\n\"\n"
  );
  
  while(true) {
    if(vars->operand.kind == VARKIND_ARRAY) {
      fprintf(fp, "v%s: .space %d\n", vars->operand.name, vars->operand.size);
    } else {
      fprintf(fp, "v%s: .word 0\n", vars->operand.name);
    }
    vars = vars->next;
    if(vars == var_list) {
      break;
    }
  }
  
  fprintf(fp,
    ".globl main\n"
    ".text\n"

    "read:\n"
    "li $v0, 4\n"
    "la $a0, _prompt\n"
    "syscall\n"
    "li $v0, 5\n"
    "syscall\n"
    "jr $ra\n"

    "write:\n"
    "li $v0, 1\n"
    "syscall\n"
    "li $v0, 4\n"
    "la $a0, _ret\n"
    "syscall\n"
    "move $v0, $0\n"
    "jr $ra\n"
    "\n"
  );
  
  do {
    switch (cur->code.kind) {
      case IC_BINOP:
        if(cur->code.operation.binop.op2.name[0] == '#') {
          fprintf(fp, "li $t7, %s\n", cur->code.operation.binop.op2.name + 1);
        } else {
          fprintf(fp, "lw $t7, v%s\n", cur->code.operation.binop.op2.name);
        }
        
        if(cur->code.operation.binop.op1.name[0] == '#') {
          fprintf(fp, "li $t6, %s\n", cur->code.operation.binop.op1.name + 1);
        } else {
          fprintf(fp, "lw $t6, v%s\n", cur->code.operation.binop.op1.name);
        }
        
        if(cur->code.operation.binop.op2.kind == VARKIND_ARRADDRESS) {
          fprintf(fp, "lw $t7, 0($t7)\n");
        }
        if(cur->code.operation.binop.op1.kind == VARKIND_ARRADDRESS) {
          fprintf(fp, "lw $t6, 0($t6)\n");
        }
        
        if(strcmp(cur->code.operation.binop.op, "+") == 0) {
          fprintf(fp, "add $t5, $t6, $t7\n");
        } else if(strcmp(cur->code.operation.binop.op, "-") == 0) {
          fprintf(fp, "sub $t5, $t6, $t7\n");
        } else if(strcmp(cur->code.operation.binop.op, "*") == 0) {
          fprintf(fp, "mul $t5, $t6, $t7\n");
        } else if(strcmp(cur->code.operation.binop.op, "/") == 0) {
          fprintf(fp, "div $t6, $t7\n" "mflo $t5\n");
        }

        if(cur->code.operation.binop.result.kind == VARKIND_ARRADDRESS) {
          fprintf(fp,
            "lw $t7, v%s\n"
            "sw $t5, 0($t7)\n",
            cur->code.operation.binop.result.name
          );
        } else {
          fprintf(fp, "sw $t5, v%s\n", cur->code.operation.binop.result.name);
        }
        break;
        
      case IC_ASSIGN:
        if (
          cur->code.operation.assign.left.kind == VARKIND_ADDRESS
          && cur->code.operation.assign.right.kind == VARKIND_ARRAY
        ) {
          fprintf(fp, "la $t7, v%s\n" "sw $t7, v%s\n",
            cur->code.operation.assign.right.name,
            cur->code.operation.assign.left.name
          );
        } else {
          if(cur->code.operation.assign.right.name[0] == '#') {
            fprintf(fp, "li $t7, %s\n", cur->code.operation.assign.right.name + 1);
          } else {
            fprintf(fp, "lw $t7, v%s\n", cur->code.operation.assign.right.name);
          }
          
          if(cur->code.operation.assign.right.kind == VARKIND_ARRADDRESS) {
            fprintf(fp, "lw $t7, 0($t7)\n");
          }
          
          if(cur->code.operation.assign.left.kind == VARKIND_ARRADDRESS) {
            fprintf(fp,
              "lw $t6, v%s\n"
              "sw $t7, 0($t6)\n",
              cur->code.operation.assign.left.name
            );
          } else {
            fprintf(fp, "sw $t7, v%s\n", cur->code.operation.assign.left.name);
          }
        }
        break;
        
      case IC_LABEL:
        fprintf(fp, "%s:\n", cur->code.operation.with_name.name);
        break;
        
      case IC_FUNCTION:
        free_cache(args_cache);
        free_cache(params_cache);
        fprintf(fp, "%s:\n", cur->code.operation.with_name.name);
        break;
        
      case IC_GOTO:
        fprintf(fp, "j %s\n", cur->code.operation.with_name.name);
        break;
        
      case IC_ARG:
        if(cur->code.operation.with_operand.operand.name[0] == '#') {
          push_back_cache(args_cache, cur->code.operation.with_operand.operand.name + 1, true, false);
        } else {
          push_back_cache(args_cache, cur->code.operation.with_operand.operand.name, false, 
                         cur->code.operation.with_operand.operand.kind == VARKIND_ARRADDRESS);
        }
        break;
        
      case IC_PARAM:
        fprintf(fp,
          "lw $t3, 0($sp)\n"
          "sw $t3, v%s\n"
          "addi $sp, $sp, 4\n",
          cur->code.operation.with_operand.operand.name
        );
        push_back_cache(params_cache, cur->code.operation.with_operand.operand.name, false, false);
        break;
        
      case IC_READ:
        fprintf(fp,
          "addi $sp, $sp, -4\n"
          "sw $ra, 0($sp)\n"
          "jal read\n"
          "lw $ra, 0($sp)\n"
          "addi $sp, $sp, 4\n"
          "sw $v0, v%s\n",
          cur->code.operation.with_operand.operand.name
        );
        break;
        
      case IC_WRITE:
        if(cur->code.operation.with_operand.operand.name[0] == '#') {
          fprintf(fp, "li $a0, %s\n", cur->code.operation.with_operand.operand.name + 1);
        } else {
          fprintf(fp, "lw $a0, v%s\n", cur->code.operation.with_operand.operand.name);
        }
        
        if(cur->code.operation.with_operand.operand.kind == VARKIND_ARRADDRESS) {
          fprintf(fp, "lw $a0, 0($a0)\n");
        }
        
        fprintf(fp,
          "addi $sp, $sp, -4\n"
          "sw $ra, 0($sp)\n"
          "jal write\n"
          "lw $ra, 0($sp)\n"
          "addi $sp, $sp, 4\n"
          "\n"
        );
        break;
        
      case IC_RETURN:
        if(cur->code.operation.with_operand.operand.name[0] == '#') {
          fprintf(fp, "li $v0, %s\n", cur->code.operation.with_operand.operand.name + 1);
        } else {
          fprintf(fp, "lw $v0, v%s\n", cur->code.operation.with_operand.operand.name);
        }
        
        if(cur->code.operation.with_operand.operand.kind == VARKIND_ARRADDRESS) {
          fprintf(fp, "lw $v0, 0($v0)\n");
        }
        
        fprintf(fp, "jr $ra\n\n");
        break;
        
      case IC_IF_GOTO:
        if(cur->code.operation.if_goto.right.name[0] == '#') {
          fprintf(fp, "li $t7, %s\n", cur->code.operation.if_goto.right.name + 1);
        } else {
          fprintf(fp, "lw $t7, v%s\n", cur->code.operation.if_goto.right.name);
        }
        
        if(cur->code.operation.if_goto.left.name[0] == '#') {
          fprintf(fp, "li $t6, %s\n", cur->code.operation.if_goto.left.name + 1);
        } else {
          fprintf(fp, "lw $t6, v%s\n", cur->code.operation.if_goto.left.name);
        }
        
        if(cur->code.operation.if_goto.right.kind == VARKIND_ARRADDRESS) {
          fprintf(fp, "lw $t7, 0($t7)\n");
        }
        if(cur->code.operation.if_goto.left.kind == VARKIND_ARRADDRESS) {
          fprintf(fp, "lw $t6, 0($t6)\n");
        }

        if(strcmp(cur->code.operation.if_goto.op, ">") == 0) {
          fprintf(fp, "bgt $t6, $t7, %s\n", cur->code.operation.if_goto.label);
        } else if(strcmp(cur->code.operation.if_goto.op, "<") == 0) {
          fprintf(fp, "blt $t6, $t7, %s\n", cur->code.operation.if_goto.label);
        } else if(strcmp(cur->code.operation.if_goto.op, ">=") == 0) {
          fprintf(fp, "bge $t6, $t7, %s\n", cur->code.operation.if_goto.label);
        } else if(strcmp(cur->code.operation.if_goto.op, "<=") == 0) {
          fprintf(fp, "ble $t6, $t7, %s\n", cur->code.operation.if_goto.label);
        } else if(strcmp(cur->code.operation.if_goto.op, "==") == 0) {
          fprintf(fp, "beq $t6, $t7, %s\n", cur->code.operation.if_goto.label);
        } else if(strcmp(cur->code.operation.if_goto.op, "!=") == 0) {
          fprintf(fp, "bne $t6, $t7, %s\n", cur->code.operation.if_goto.label);
        }
        break;
        
      case IC_ALLOC:
        // ! TODO - 保持原样
        break;
        
      case IC_CALL:
        fprintf(fp,
          "addi $sp, $sp, -4\n"
          "sw $ra, 0($sp)\n"
        );
        
        cache_t* param_tmp = params_cache;
        while (param_tmp->next != NULL) {
          param_tmp = param_tmp->next;
          fprintf(fp,
            "addi $sp, $sp, -4\n"
            "lw $t4, v%s\n"
            "sw $t4, 0($sp)\n",
            param_tmp->name
          );
        }
        
        cache_t* arg_tmp = args_cache;
        while(arg_tmp->next != NULL) {
          arg_tmp = arg_tmp->next;
          if(arg_tmp->is_instant_num) {
            fprintf(fp,
              "li $t3, %s\n"
              "addi $sp, $sp, -4\n"
              "sw $t3, 0($sp)\n",
              arg_tmp->name
            );
          } else {
            if(arg_tmp->is_getting_address) {
              fprintf(fp,
                "lw $t3, v%s\n"
                "lw $t3, 0($t3)\n"
                "addi $sp, $sp, -4\n"
                "sw $t3, 0($sp)\n",
                arg_tmp->name
              );
            } else {
              fprintf(fp,
                "lw $t3, v%s\n"
                "addi $sp, $sp, -4\n"
                "sw $t3, 0($sp)\n",
                arg_tmp->name
              );
            }
          }
        }
        
        fprintf(fp, "jal %s\n", cur->code.operation.call.func_name);
        
        while(param_tmp != params_cache) {
          fprintf(fp,
            "lw $t4, 0($sp)\n"
            "sw $t4, v%s\n"
            "addi $sp, $sp, 4\n",
            param_tmp->name
          );
          param_tmp = param_tmp->prev;
        }
        
        fprintf(fp,
          "lw $ra, 0($sp)\n"
          "addi $sp, $sp, 4\n"
          "sw $v0, v%s\n",
          cur->code.operation.call.operand.name
        );
        free_cache(args_cache);
        break;
        
      case IC_LITERAL:
        fprintf(fp, "%s", cur->code.operation.with_name.name);
        break;
        
      default:
        fprintf(stderr, "Fatal: Unknown operation\n");
        break;
    }
    cur = cur->next;
  } while (cur != intercodes);
  
  fflush(fp);
  free(args_cache);
  free(params_cache);
  return true;
}