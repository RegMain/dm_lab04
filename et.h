#pragma once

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

int et_create(et **tree, ET_NODE_TYPE type, et_node_value value);

int et_push(et *tree, et *subtree, int is_left);

// Parses and reduces the expression, including DIF nodes. Returns 0 on success.
// On failure returns the parsing or reduction error and leaves *tree null.
int et_build_from_string(const char *str, et **tree);

int et_delete(et *tree);

// Deep copy; a null node produces an empty copy. On failure *copy stays null.
int et_copy(et *node, et **copy);

int et_reduce(et *tree);

int et_df(et *tree, char *var);
