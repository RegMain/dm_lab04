#pragma once

typedef enum {
  ET_ERROR_GET_NODE_TYPE_NULL = 101,
  ET_ERROR_GET_OPERAND_TYPE_NULL = 102,
  ET_ERROR_GET_OPERAND_TYPE_WRONG_NODE = 103,
  ET_ERROR_GET_OPERATION_NULL = 104,
  ET_ERROR_GET_OPERATION_WRONG_NODE = 105,
  ET_ERROR_GET_VALUE_NULL_ARGUMENT = 106,
  ET_ERROR_GET_VALUE_WRONG_NODE = 107,
  ET_ERROR_GET_VALUE_WRONG_OPERAND = 108,
  ET_ERROR_GET_VARIABLE_NULL_ARGUMENT = 109,
  ET_ERROR_GET_VARIABLE_WRONG_NODE = 110,
  ET_ERROR_GET_VARIABLE_WRONG_OPERAND = 111,
  ET_ERROR_CREATE_NULL_OUTPUT = 112,
  ET_ERROR_CREATE_INVALID_NODE = 113,
  ET_ERROR_CREATE_NO_MEMORY = 900,
  ET_ERROR_COPY_NULL_OUTPUT = 114,
  ET_ERROR_COPY_NO_MEMORY = 900,
  ET_ERROR_PUSH_NULL_TREE = 115,
  ET_ERROR_PUSH_NULL_SUBTREE = 116,
  ET_ERROR_PUSH_OCCUPIED_CHILD = 117,
  ET_ERROR_MAKE_CONSTANT_NULL_TREE = 118,
  ET_ERROR_BUILD_NULL_ARGUMENT = 119,
  ET_ERROR_BUILD_NO_MEMORY = 900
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
ET_NODE_OPERAND_TYPE et_get_operand_type(et *node);
ET_NODE_OPERATION et_get_operation(et *node);
int et_is_value(et *node);
int et_get_value(et *node, double *value);
int et_get_variable(et *node, char **variable);
double et_perform_operation(ET_NODE_OPERATION operation, double a, double b);

int et_create(et **tree, ET_NODE_TYPE type, et_node_value value);

int et_push(et *tree, et *subtree, int is_left);

int et_build_from_string(const char *str, et **tree);

int et_delete(et *tree);

int et_copy(et *node, et **copy);

int et_reduce(et *tree);

int et_df(et *tree, char *var);

int et_make_constant_operand(et *tree, double value);

et *et_make_operation(ET_NODE_OPERATION operation, et *left, et *right);

int et_is_equal(et *tree_1, et *tree_2);

int et_is_allowed_operation(et *node);
