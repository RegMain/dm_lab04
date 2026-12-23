#include "et.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

const double ET_EPS = 1e-10;

int et_is_correct_node(ET_NODE_TYPE type, et_node_value value) {
    if (type == ET_NODE_TYPE_OPERAND) {
        return 1;
    } else if (type == ET_NODE_TYPE_OPERATION) {
        return (value.operation >= ET_NODE_OPERATION_AINV && value.operation <= ET_NODE_OPERATION_LN);
    }
    return 0;
}

int et_get_node_type(et *node) {
    if (!node) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    return node->type;
}

int et_get_operand_type(et *node) {
    if (!node) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    if (node->type != ET_NODE_TYPE_OPERAND) {
        return ET_ERROR_EXPECTED_OPERAND;
    }
    return node->value.operand.type;
}

int et_get_operation(et *node) {
    if (!node) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    if (node->type != ET_NODE_TYPE_OPERATION) {
        return ET_ERROR_EXPECTED_OPERATION;
    }
    return node->value.operation;
}

int et_is_value(et *node) {
    return et_get_operand_type(node) == ET_NODE_OPERAND_TYPE_VAL;
}

int et_get_value(et *node, double *value) {
    if (!node || !value) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    if (node->type != ET_NODE_TYPE_OPERAND) {
        return ET_ERROR_EXPECTED_OPERAND;
    }
    if (node->value.operand.type != ET_NODE_OPERAND_TYPE_VAL) {
        return ET_ERROR_EXPECTED_VALUE;
    }
    *value = node->value.operand.value.val;
    return 0;
}

int et_get_variable(et *node, char **variable) {
    if (!node || !variable) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    if (node->type != ET_NODE_TYPE_OPERAND) {
        return ET_ERROR_EXPECTED_OPERAND;
    }
    if (node->value.operand.type != ET_NODE_OPERAND_TYPE_VAR) {
        return ET_ERROR_EXPECTED_VARIABLE;
    }
    *variable = node->value.operand.value.var;
    return 0;
}

int et_create(et **tree, ET_NODE_TYPE type, et_node_value value) {
    if (!tree) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    if (!et_is_correct_node(type, value)) {
        return ET_ERROR_INVALID_NODE;
    }

    et *node = (et *)malloc(sizeof(et));

    if (!node) {
        return ET_ERROR_NO_MEMORY;
    }

    node->left = NULL;
    node->right = NULL;
    node->type = type;
    node->value = value;

    *tree = node;
    return 0;
}

int et_delete(et *tree) {
    if (!tree) {
        return 0;
    }
    if (tree->left) {
        et_delete(tree->left);
    }
    if (tree->right) {
        et_delete(tree->right);
    }
    if (tree->type == ET_NODE_TYPE_OPERAND && tree->value.operand.type == ET_NODE_OPERAND_TYPE_VAR) {
        if (tree->value.operand.value.var) {
            free(tree->value.operand.value.var);
        }
    }
    free(tree);
    return 0;
}

int et_copy(et *node, et **copy) {
    if (!copy) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    *copy = NULL;
    if (!node) {
        return 0;
    }

    et *result;
    int code = et_create(&result, node->type, node->value);
    if (code) {
        return code;
    }
    if (et_get_operand_type(node) == ET_NODE_OPERAND_TYPE_VAR && node->value.operand.value.var) {
        char *var = node->value.operand.value.var;
        size_t size = strlen(var) + 1;
        result->value.operand.value.var = (char *)malloc(size);
        if (!result->value.operand.value.var) {
            et_delete(result);
            return ET_ERROR_NO_MEMORY;
        }
        memcpy(result->value.operand.value.var, var, size);
    }

    code = et_copy(node->left, &result->left);
    if (!code) {
        code = et_copy(node->right, &result->right);
    }
    if (code) {
        et_delete(result);
        return code;
    }
    *copy = result;
    return 0;
}

int et_push(et *tree, et *subtree, int is_left) {
    if (!tree) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    if (!subtree) {
        return ET_ERROR_NULL_ARGUMENT;
    }

    if (!tree->left && is_left) {
        tree->left = subtree;
        return 0;
    }
    if (!tree->right && !is_left) {
        tree->right = subtree;
        return 0;
    }

    return ET_ERROR_OCCUPIED_CHILD;
}

int et_make_constant_operand(et *tree, double value) {
    if (!tree) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    if (tree->type == ET_NODE_TYPE_OPERAND && tree->value.operand.type == ET_NODE_OPERAND_TYPE_VAR) {
        if (tree->value.operand.value.var) {
            free(tree->value.operand.value.var);
        }
    }
    tree->type = ET_NODE_TYPE_OPERAND;
    tree->value.operand.type = ET_NODE_OPERAND_TYPE_VAL;
    tree->value.operand.value.val = value;
    tree->left = NULL;
    tree->right = NULL;
    return 0;
}

et *et_make_operation(ET_NODE_OPERATION operation, et *left, et *right) {
    int binary = (operation >= ET_NODE_OPERATION_ADD && operation <= ET_NODE_OPERATION_DIF) ||
                 operation == ET_NODE_OPERATION_LOG;
    et_node_value value;
    value.operation = operation;
    et *node;
    if (!left || binary != (right != NULL) || et_create(&node, ET_NODE_TYPE_OPERATION, value)) {
        et_delete(left);
        et_delete(right);
        return NULL;
    }
    node->left = left;
    node->right = right;
    return node;
}

int et_is_equal(et *tree_1, et *tree_2) {
    if (!tree_1 || !tree_2) {
        return tree_1 == tree_2;
    }
    if (tree_1->type != tree_2->type) {
        return 0;
    }
    if (tree_1->type == ET_NODE_TYPE_OPERAND) {
        if (tree_1->value.operand.type != tree_2->value.operand.type) {
            return 0;
        }
        if (tree_1->value.operand.type == ET_NODE_OPERAND_TYPE_VAL) {
            return fabs(tree_1->value.operand.value.val - tree_2->value.operand.value.val) < ET_EPS;
        }
        return tree_1->value.operand.value.var && tree_2->value.operand.value.var &&
               strcmp(tree_1->value.operand.value.var, tree_2->value.operand.value.var) == 0;
    }
    return tree_1->value.operation == tree_2->value.operation &&
           et_is_equal(tree_1->left, tree_2->left) && et_is_equal(tree_1->right, tree_2->right);
}
