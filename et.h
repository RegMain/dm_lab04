#pragma once

#include <stdio.h>
#include "trie.h"

extern const double ET_EPS;

typedef enum {
  ET_OK = 0,
  ET_ERROR_NULL_ARGUMENT = 1,
  ET_ERROR_EXPECTED_OPERAND = 101,
  ET_ERROR_EXPECTED_OPERATION = 102,
  ET_ERROR_EXPECTED_VALUE = 103,
  ET_ERROR_EXPECTED_VARIABLE = 104,
  ET_ERROR_INVALID_NODE = 105,
  ET_ERROR_OCCUPIED_CHILD = 106,
  ET_ERROR_SYNTAX = 107,
  ET_ERROR_NONFINITE_VALUE = 108,
  ET_ERROR_DIVISION_BY_ZERO = 109,
  ET_ERROR_NO_MEMORY = 2,
  ET_ERROR_WRONG_FILE = 110,
  ET_ERROR_UNKNOWN_VARIABLE = 111,
} ET_ERROR;

typedef enum {
  ET_NODE_TYPE_OPERAND,
  ET_NODE_TYPE_OPERATION
} ET_NODE_TYPE;

typedef enum {
  ET_NODE_OPERATION_AINV,
  ET_NODE_OPERATION_MINV,
  ET_NODE_OPERATION_ADD,
  ET_NODE_OPERATION_SUB,
  ET_NODE_OPERATION_MUL,
  ET_NODE_OPERATION_DIV,
  ET_NODE_OPERATION_POW,
  ET_NODE_OPERATION_DIF,
  ET_NODE_OPERATION_SIN,
  ET_NODE_OPERATION_COS,
  ET_NODE_OPERATION_TG,
  ET_NODE_OPERATION_CTG,
  ET_NODE_OPERATION_LOG,
  ET_NODE_OPERATION_LN
} ET_NODE_OPERATION;

typedef enum {
  ET_NODE_OPERAND_TYPE_VAR,
  ET_NODE_OPERAND_TYPE_VAL
} ET_NODE_OPERAND_TYPE;

typedef struct {
  ET_NODE_OPERAND_TYPE type;
  union {
    char *var;
    double val;
  } value;
} et_node_operand;

typedef union {
  ET_NODE_OPERATION operation;
  et_node_operand operand;
} et_node_value;

typedef struct et {
  ET_NODE_TYPE type;
  et_node_value value;
  struct et *left;
  struct et *right;
} et;

int et_is_correct_node(ET_NODE_TYPE type, et_node_value value);
int et_get_node_type(et *node);
int et_get_operand_type(et *node);
int et_get_operation(et *node);
int et_is_value(et *node);
int et_get_value(et *node, double *value);
int et_get_variable(et *node, char **variable);
double et_perform_operation(ET_NODE_OPERATION operation, double a, double b);

int et_create(et **tree, ET_NODE_TYPE type, et_node_value value);

int et_push(et *tree, et *subtree, int is_left);

int et_build_from_string(const char *str, et **tree, trie **variables);

int et_build_from_file(FILE *file, et **tree);

int et_delete(et *tree);

int et_copy(et *node, et **copy);

int et_reduce(et *tree);

int et_df(et *tree, char *var);

int et_make_constant_operand(et *tree, double value);

et *et_make_operation(ET_NODE_OPERATION operation, et *left, et *right);

int et_is_equal(et *tree_1, et *tree_2);

int et_is_allowed_value(double value);

int et_is_allowed_operation(ET_NODE_OPERATION operation, double a, double b);

int et_is_allowed_node(et *node);

int et_calculate(et *tree, trie *vars, double *value);
