#include "et.h"
#include "stack.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

const int ET_MAX_AMOUNT_OF_SYMBOLS_IN_EXPRESSION = 5000;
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

double et_perform_operation(ET_NODE_OPERATION operation, double a, double b) {
    switch (operation) {
        case ET_NODE_OPERATION_AINV: return -a;
        case ET_NODE_OPERATION_MINV: return 1/a;
        case ET_NODE_OPERATION_ADD: return a + b;
        case ET_NODE_OPERATION_SUB: return a - b;
        case ET_NODE_OPERATION_MUL: return a * b;
        case ET_NODE_OPERATION_DIV: return a / b;
        case ET_NODE_OPERATION_POW: return pow(a, b);
        case ET_NODE_OPERATION_DIF: return 0;
        case ET_NODE_OPERATION_SIN: return sin(a);
        case ET_NODE_OPERATION_COS: return cos(a);
        case ET_NODE_OPERATION_TG: return tan(a);
        case ET_NODE_OPERATION_CTG: return 1 / tan(a);
        case ET_NODE_OPERATION_LOG: return log(a) / log(b);
        case ET_NODE_OPERATION_LN: return log(a);
    }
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


static int et_parse_priority(int operation) {
    switch (operation) {
        case ET_NODE_OPERATION_ADD:
        case ET_NODE_OPERATION_SUB: return 1;
        case ET_NODE_OPERATION_MUL:
        case ET_NODE_OPERATION_DIV: return 2;
        case ET_NODE_OPERATION_AINV: return 3;
        case ET_NODE_OPERATION_POW: return 4;
        default: return 0;
    }
}

static int et_parse_function(const char *name, size_t length) {
    static const char *const names[] = {
        [ET_NODE_OPERATION_SIN] = "sin",
        [ET_NODE_OPERATION_COS] = "cos",
        [ET_NODE_OPERATION_TG] = "tg",
        [ET_NODE_OPERATION_CTG] = "ctg",
        [ET_NODE_OPERATION_LOG] = "log",
        [ET_NODE_OPERATION_LN] = "ln"
    };
    for (int op = ET_NODE_OPERATION_SIN; op <= ET_NODE_OPERATION_LN; op++) {
        if (names[op] && strlen(names[op]) == length && !memcmp(name, names[op], length)) {
            return op;
        }
    }
    return -1;
}

static int et_parse_apply(stack_t **values, ET_NODE_OPERATION operation) {
    int binary = (operation >= ET_NODE_OPERATION_ADD && operation <= ET_NODE_OPERATION_POW) ||
                 operation == ET_NODE_OPERATION_LOG || operation == ET_NODE_OPERATION_DIF;
    if (!*values || (binary && !(*values)->next)) {
        return ET_ERROR_SYNTAX;
    }
    et *node;
    int code = et_create(&node, ET_NODE_TYPE_OPERATION, (et_node_value){.operation = operation});
    if (code) {
        return code;
    }
    if (binary) {
        node->right = stack_pop(values);
    }
    node->left = (*values)->value;
    (*values)->value = node;
    return 0;
}

static int et_parse(const char *p, char *operators, stack_t **values, trie *variables) {
    size_t count = 0;
    int need_operand = 1;
    int need_variable = 0;
    while (*p) {
        unsigned char c = *p;
        if (isspace(c)) {
            p++;
            continue;
        }
        if (need_operand) {
            if (need_variable && !isalpha(c) && c != '_') {
                return ET_ERROR_SYNTAX;
            }
            if (c == '(' || c == '-') {
                operators[count++] = c == '(' ? '(' : ET_NODE_OPERATION_AINV;
                p++;
                continue;
            }
            et_node_value value;
            if (isdigit(c) || c == '.') {
                char *end;
                value.operand.type = ET_NODE_OPERAND_TYPE_VAL;
                value.operand.value.val = strtod(p, &end);
                if (end == p || !isfinite(value.operand.value.val)) {
                    return ET_ERROR_SYNTAX;
                }
                p = end;
            } else if (isalpha(c) || c == '_') {
                const char *name = p++;
                while (isalnum((unsigned char)*p) || *p == '_') {
                    p++;
                }
                size_t length = p - name;
                while (isspace((unsigned char)*p)) {
                    p++;
                }
                if (*p == '(') {
                    int operation = et_parse_function(name, length);
                    if (need_variable || operation < 0) {
                        return ET_ERROR_SYNTAX;
                    }
                    operators[count++] = operation;
                    p++;
                    continue;
                }
                int is_pi = length == 4 && !memcmp(name, "c_pi", 4);
                int is_e = length == 3 && !memcmp(name, "c_e", 3);
                if (is_pi || is_e) {
                    if (need_variable) return ET_ERROR_SYNTAX;
                    value.operand.type = ET_NODE_OPERAND_TYPE_VAL;
                    value.operand.value.val = is_pi ? M_PI : M_E;
                } else {
                    value.operand.type = ET_NODE_OPERAND_TYPE_VAR;
                    value.operand.value.var = (char *)malloc(length + 1);
                    if (!value.operand.value.var) {
                        return ET_ERROR_NO_MEMORY;
                    }
                    memcpy(value.operand.value.var, name, length);
                    value.operand.value.var[length] = '\0';
                    if (variables) {
                        int code = trie_set(variables, value.operand.value.var, 0);
                        if (code) {
                            free(value.operand.value.var);
                            return code == TRIE_ERROR_NO_MEMORY ? ET_ERROR_NO_MEMORY : ET_ERROR_SYNTAX;
                        }
                    }
                }
            } else {
                return ET_ERROR_SYNTAX;
            }
            et *node;
            int code = et_create(&node, ET_NODE_TYPE_OPERAND, value);
            if (code) {
                if (value.operand.type == ET_NODE_OPERAND_TYPE_VAR) {
                    free(value.operand.value.var);
                }
                return code;
            }
            stack_push(values, node);
            if (stack_top(*values) != node) {
                et_delete(node);
                return ET_ERROR_NO_MEMORY;
            }
            if (need_variable) {
                int code = et_parse_apply(values, ET_NODE_OPERATION_DIF);
                if (code) {
                    return code;
                }
                need_variable = 0;
            }
            need_operand = 0;
            continue;
        }

        p++;
        if (c == '`') {
            need_operand = 1;
            need_variable = 1;
            continue;
        }
        if (c == ')' || c == ',') {
            while (count && et_parse_priority(operators[count - 1])) {
                int code = et_parse_apply(values, operators[--count]);
                if (code) {
                    return code;
                }
            }
            if (!count) {
                return ET_ERROR_SYNTAX;
            }

            int marker = operators[count - 1];
            if (c == ',') {
                if (marker != ET_NODE_OPERATION_LOG) {
                    return ET_ERROR_SYNTAX;
                }
                operators[count - 1] = ',';
                need_operand = 1;
            } else {
                count--;
                if (marker == ET_NODE_OPERATION_LOG) {
                    return ET_ERROR_SYNTAX;
                }
                if (marker != '(') {
                    int code = et_parse_apply(values, marker == ',' ? ET_NODE_OPERATION_LOG : marker);
                    if (code) {
                        return code;
                    }
                }
            }
            continue;
        }

        ET_NODE_OPERATION operation;
        switch (c) {
            case '+': operation = ET_NODE_OPERATION_ADD; break;
            case '-': operation = ET_NODE_OPERATION_SUB; break;
            case '*': operation = ET_NODE_OPERATION_MUL; break;
            case '/': operation = ET_NODE_OPERATION_DIV; break;
            case '^': operation = ET_NODE_OPERATION_POW; break;
            default: return ET_ERROR_SYNTAX;
        }
        int priority = et_parse_priority(operation);
        while (count) {
            int top_priority = et_parse_priority(operators[count - 1]);
            if (top_priority < priority || (top_priority == priority && operation == ET_NODE_OPERATION_POW)) {
                break;
            }
            int code = et_parse_apply(values, operators[--count]);
            if (code) {
                return code;
            }
        }
        operators[count++] = operation;
        need_operand = 1;
    }

    if (need_operand) {
        return ET_ERROR_SYNTAX;
    }
    while (count) {
        int operation = operators[--count];
        if (!et_parse_priority(operation)) {
            return ET_ERROR_SYNTAX;
        }
        int code = et_parse_apply(values, operation);
        if (code) {
            return code;
        }
    }
    return *values && !(*values)->next ? ET_OK : ET_ERROR_SYNTAX;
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

int et_is_allowed_value(double value) {
    return isfinite(value) ? ET_OK : ET_ERROR_NONFINITE_VALUE;
}

int et_is_allowed_operation(ET_NODE_OPERATION operation, double a, double b) {

    int code = et_is_allowed_value(a);
    if (operation == ET_NODE_OPERATION_ADD || operation == ET_NODE_OPERATION_SUB ||
        operation == ET_NODE_OPERATION_DIV || operation == ET_NODE_OPERATION_POW ||
        operation == ET_NODE_OPERATION_DIF || operation == ET_NODE_OPERATION_LOG) {
        code |= et_is_allowed_value(b);
    }
    if (code) {
        return code;
    }

    if (operation == ET_NODE_OPERATION_DIV || operation == ET_NODE_OPERATION_MINV) {
        double problem = operation == ET_NODE_OPERATION_DIV ? b : a;
        return (fabs(problem) < ET_EPS) ? ET_ERROR_DIVISION_BY_ZERO : ET_OK;
    }

    if (operation == ET_NODE_OPERATION_CTG) {
        return (fabs(sin(a)) < ET_EPS) ? ET_ERROR_DIVISION_BY_ZERO : ET_OK;
    }

    return ET_OK;
}

int et_is_allowed_node(et *node) {
    if (!node) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    if (node->type == ET_NODE_TYPE_OPERAND) {
        if (et_is_value(node)) {
            double value;
            et_get_value(node, &value);
            return isfinite(value) ? ET_OK : ET_ERROR_NONFINITE_VALUE;
        }
        return ET_ERROR_EXPECTED_VALUE;
    } else if (node->type == ET_NODE_TYPE_OPERATION) {
        double left = 0, right = 0;
        ET_NODE_OPERATION operation = et_get_operation(node);
        if (node->right && et_get_value(node->right, &right)) return ET_OK;
        if (et_get_value(node->left, &left)) {
            if (operation != ET_NODE_OPERATION_DIV || !node->right) return ET_OK;
        }
        return et_is_allowed_operation(operation, left, right);
    }
    return ET_ERROR_INVALID_NODE;
}

static void et_replace_with_constant(et *tree, double value) {
    et_delete(tree->left);
    et_delete(tree->right);
    et_make_constant_operand(tree, value);
}

static int et_df_inner(et *tree, char *var) {
    if (!tree || !var) {
        return ET_ERROR_NULL_ARGUMENT;
    }

    if (et_get_node_type(tree) == ET_NODE_TYPE_OPERAND) {
        char *name;
        int same = !et_get_variable(tree, &name) && name && !strcmp(name, var);
        et_replace_with_constant(tree, same);
        return 0;
    }

    int operation = et_get_operation(tree);
    if (operation == ET_ERROR_EXPECTED_OPERATION) {
        return operation;
    }
    int binary = (operation >= ET_NODE_OPERATION_ADD && operation <= ET_NODE_OPERATION_DIF) ||
                 operation == ET_NODE_OPERATION_LOG;
    if (!tree->left || binary != (tree->right != NULL)) {
        return ET_ERROR_INVALID_NODE;
    }
    int code;
    switch (operation) {
        case ET_NODE_OPERATION_AINV: return et_df_inner(tree->left, var);
        case ET_NODE_OPERATION_MINV: {
            et_node_value value = {.operand = {ET_NODE_OPERAND_TYPE_VAL, {.val = 1}}};
            et *one;
            code = et_create(&one, ET_NODE_TYPE_OPERAND, value);
            if (code) {
                return code;
            }
            tree->value.operation = ET_NODE_OPERATION_DIV;
            tree->right = tree->left;
            tree->left = one;
            code = et_df_inner(tree, var);
            if (code) {
                return code;
            }
            break;
        }
        case ET_NODE_OPERATION_ADD:
        case ET_NODE_OPERATION_SUB: {
            code = et_df_inner(tree->left, var);
            if (code) {
                return code;
            }
            code = et_df_inner(tree->right, var);
            if (code) {
                return code;
            }
            break;
        }

        case ET_NODE_OPERATION_MUL: {
            et *expr1 = tree->left, *expr2 = tree->right;
            et *copy1, *copy2;
            code = et_copy(expr1, &copy1);
            if (code) {
                return code;
            }
            code = et_copy(expr2, &copy2);
            if (code) {
                et_delete(copy1);
                return code;
            }
            et *right = et_make_operation(ET_NODE_OPERATION_MUL, copy1, copy2);
            if (!right) {
                return ET_ERROR_NO_MEMORY;
            }
            tree->left = NULL;
            tree->right = NULL;
            et *left = et_make_operation(ET_NODE_OPERATION_MUL, expr1, expr2);
            if (!left) {
                et_delete(right);
                return ET_ERROR_NO_MEMORY;
            }
            tree->value.operation = ET_NODE_OPERATION_ADD;
            tree->left = left;
            tree->right = right;

            code = et_df_inner(tree->left->left, var);
            if (code) {
                return code;
            }
            code = et_df_inner(tree->right->right, var);
            if (code) {
                return code;
            }

            break;

        }
        case ET_NODE_OPERATION_DIV: {
            tree->value.operation = ET_NODE_OPERATION_DIV;
            et *expr1 = tree->left, *expr2 = tree->right;
            et_node_value value;
            value.operation = ET_NODE_OPERATION_POW;
            code = et_create(&tree->right, ET_NODE_TYPE_OPERATION, value);
            if (code) {
                return code;
            }

            tree->right->left = expr2;
            value.operand.type = ET_NODE_OPERAND_TYPE_VAL;
            value.operand.value.val = 2;
            code = et_create(&tree->right->right, ET_NODE_TYPE_OPERAND, value);
            if (code) {
                return code;
            }

            value.operation = ET_NODE_OPERATION_MUL;
            code = et_create(&tree->left, ET_NODE_TYPE_OPERATION, value);
            if (code) {
                return code;
            }
            tree->left->left = expr1;
            code = et_copy(expr2, &tree->left->right);
            if (code) {
                return code;
            }

            code = et_df_inner(tree->left, var);
            if (code) {
                return code;
            }
            tree->left->value.operation = ET_NODE_OPERATION_SUB;
            break;
        }
        case ET_NODE_OPERATION_DIF: {
            et *left = tree->left, *right = tree->right;
            char *dif_var;
            code = et_get_variable(right, &dif_var);
            if (code) {
                return code;
            }
            if (!dif_var || !*dif_var) {
                return ET_ERROR_EXPECTED_VARIABLE;
            }
            code = et_df_inner(left, dif_var);
            if (code) {
                return code;
            }
            *tree = *left;
            free(left);
            if (*var) {
                code = et_df_inner(tree, var);
            }
            et_delete(right);
            return code;
        }
        case ET_NODE_OPERATION_POW: {
            double exponent;
            et *factor = NULL;
            if (!et_get_value(tree->right, &exponent)) {
                if (exponent == 0) {
                    et_replace_with_constant(tree, 0);
                    return 0;
                }
                if (exponent == 1) {
                    et *base = tree->left;
                    et_delete(tree->right);
                    *tree = *base;
                    free(base);
                    return et_df_inner(tree, var);
                }
                et *base;
                code = et_copy(tree->left, &base);
                if (code) {
                    return code;
                }
                et_node_value value = {.operand = {ET_NODE_OPERAND_TYPE_VAL, {.val = exponent - 1}}};
                et *degree, *coefficient;
                code = et_create(&degree, ET_NODE_TYPE_OPERAND, value);
                if (code) {
                    et_delete(base);
                    return code;
                }
                value.operand.value.val = exponent;
                code = et_create(&coefficient, ET_NODE_TYPE_OPERAND, value);
                if (code) {
                    et_delete(base);
                    et_delete(degree);
                    return code;
                }
                factor = et_make_operation(ET_NODE_OPERATION_MUL, coefficient,
                    et_make_operation(ET_NODE_OPERATION_POW, base, degree));
                if (!factor) {
                    return ET_ERROR_NO_MEMORY;
                }
                code = et_df_inner(tree->left, var);
            } else {
                et *power;
                code = et_copy(tree, &power);
                if (code) {
                    return code;
                }
                et *log, *product;
                code = et_create(&log, ET_NODE_TYPE_OPERATION, (et_node_value){.operation = ET_NODE_OPERATION_LN});
                if (code) {
                    et_delete(power);
                    return code;
                }
                code = et_create(&product, ET_NODE_TYPE_OPERATION, (et_node_value){.operation = ET_NODE_OPERATION_MUL});
                if (code) {
                    et_delete(power);
                    et_delete(log);
                    return code;
                }
                log->left = tree->left;
                product->left = tree->right;
                product->right = log;
                tree->value.operation = ET_NODE_OPERATION_MUL;
                tree->left = power;
                tree->right = product;
                return et_df_inner(product, var);
            }
            if (code) {
                et_delete(factor);
                return code;
            }
            et_delete(tree->right);
            tree->value.operation = ET_NODE_OPERATION_MUL;
            tree->right = factor;
            break;
        }
        case ET_NODE_OPERATION_SIN:
        case ET_NODE_OPERATION_COS:
        case ET_NODE_OPERATION_TG:
        case ET_NODE_OPERATION_CTG:
        case ET_NODE_OPERATION_LN: {
            ET_NODE_OPERATION operation = et_get_operation(tree);
            et *factor;
            code = et_copy(tree->left, &factor);
            if (code) {
                return code;
            }
            if (operation == ET_NODE_OPERATION_SIN || operation == ET_NODE_OPERATION_TG) {
                factor = et_make_operation(ET_NODE_OPERATION_COS, factor, NULL);
            } else if (operation != ET_NODE_OPERATION_LN) {
                factor = et_make_operation(ET_NODE_OPERATION_SIN, factor, NULL);
            }
            if (operation == ET_NODE_OPERATION_TG || operation == ET_NODE_OPERATION_CTG) {
                et_node_value value = {.operand = {ET_NODE_OPERAND_TYPE_VAL, {.val = 2}}};
                et *degree;
                code = et_create(&degree, ET_NODE_TYPE_OPERAND, value);
                if (code) {
                    et_delete(factor);
                    return code;
                }
                factor = et_make_operation(ET_NODE_OPERATION_POW, factor, degree);
            }
            if (operation != ET_NODE_OPERATION_SIN && operation != ET_NODE_OPERATION_COS) {
                factor = et_make_operation(ET_NODE_OPERATION_MINV, factor, NULL);
            }
            if (operation == ET_NODE_OPERATION_COS || operation == ET_NODE_OPERATION_CTG) {
                factor = et_make_operation(ET_NODE_OPERATION_AINV, factor, NULL);
            }
            if (!factor) {
                return ET_ERROR_NO_MEMORY;
            }
            code = et_df_inner(tree->left, var);
            if (code) {
                et_delete(factor);
                return code;
            }
            tree->value.operation = ET_NODE_OPERATION_MUL;
            tree->right = factor;
            break;
        }
        case ET_NODE_OPERATION_LOG: {
            et *left, *right;
            et_node_value value = {.operation = ET_NODE_OPERATION_LN};
            code = et_create(&left, ET_NODE_TYPE_OPERATION, value);
            if (code) {
                return code;
            }
            code = et_create(&right, ET_NODE_TYPE_OPERATION, value);
            if (code) {
                et_delete(left);
                return code;
            }
            left->left = tree->left;
            right->left = tree->right;
            tree->left = left;
            tree->right = right;
            tree->value.operation = ET_NODE_OPERATION_DIV;
            return et_df_inner(tree, var);
        }
        default: return ET_ERROR_INVALID_NODE;
    }
    return 0;
}

int et_df(et *tree, char *var) {
    if (!tree || !var) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    int code = et_df_inner(tree, var);
    return code ? code : et_reduce(tree);
}

int et_reduce(et *tree) {
    if (!tree || tree->type == ET_NODE_TYPE_OPERAND) {
        return 0;
    }

    if (et_get_operation(tree) == ET_NODE_OPERATION_DIF) {
        int code = et_df(tree, "");
        return code ? code : 0;
    }

    int code_left = et_reduce(tree->left);
    int code_right = et_reduce(tree->right);

    if (code_left) {
        return code_left;
    }
    if (code_right) {
        return code_right;
    }
    int code_node = et_is_allowed_node(tree);
    if (code_node) {
        return code_node;
    }

    ET_NODE_OPERATION operation = et_get_operation(tree);
    int type_left = et_get_node_type(tree->left);
    int type_right = et_get_node_type(tree->right);
    et *left = tree->left;
    et *right = tree->right;
    double argument;
    if (!right && (operation == ET_NODE_OPERATION_AINV || operation == ET_NODE_OPERATION_MINV ||
                   (operation >= ET_NODE_OPERATION_SIN && operation <= ET_NODE_OPERATION_CTG) ||
                   operation == ET_NODE_OPERATION_LN) && !et_get_value(left, &argument)) {
        et_replace_with_constant(tree, et_perform_operation(operation, argument, 0));
        return 0;
    }
    if (type_left == ET_NODE_TYPE_OPERAND && type_right == ET_NODE_TYPE_OPERAND) {
        int operand_type_left = et_get_operand_type(tree->left);
        int operand_type_right = et_get_operand_type(tree->right);
        double value;
        if (operand_type_left == ET_NODE_OPERAND_TYPE_VAL && operand_type_right == ET_NODE_OPERAND_TYPE_VAL) {
            double value_left, value_right;
            et_get_value(tree->left, &value_left);
            et_get_value(tree->right, &value_right);
            et_replace_with_constant(tree, et_perform_operation(et_get_operation(tree), value_left, value_right));
            return 0;
        } else if (operand_type_left == ET_NODE_OPERAND_TYPE_VAL || operand_type_right == ET_NODE_OPERAND_TYPE_VAL) {
            if (operand_type_left == ET_NODE_OPERAND_TYPE_VAL) {
                et_get_value(tree->left, &value);
            } else {
                et_get_value(tree->right, &value);
            }
            if (fabs(value) < ET_EPS) {
                switch (et_get_operation(tree)) {
                    case ET_NODE_OPERATION_ADD: {
                        if (operand_type_left == ET_NODE_OPERAND_TYPE_VAR) {
                            *tree = *left;
                            free(left);
                            et_delete(right);
                        } else {
                            *tree = *right;
                            free(right);
                            et_delete(left);
                        }
                        return 0;
                    }
                    case ET_NODE_OPERATION_SUB: {
                        if (operand_type_left == ET_NODE_OPERAND_TYPE_VAR) {
                            *tree = *left;
                            et_delete(right);
                            free(left);
                        } else {
                            tree->value.operation = ET_NODE_OPERATION_AINV;
                            tree->left = right;
                            tree->right = NULL;
                            et_delete(left);
                        }
                        return 0;
                    }
                    case ET_NODE_OPERATION_MUL: {
                        et_delete(left);
                        et_delete(right);
                        et_make_constant_operand(tree, 0);
                        return 0;
                    }
                    case ET_NODE_OPERATION_DIV: {
                        et_delete(left);
                        et_delete(right);
                        et_make_constant_operand(tree, 0);
                        return 0;
                    }
                    case ET_NODE_OPERATION_POW: {
                        et_delete(left);
                        et_delete(right);
                        if (operand_type_left == ET_NODE_OPERAND_TYPE_VAR) {
                            value = 1;
                        } else {
                            value = 0;
                        }
                        et_make_constant_operand(tree, value);
                        return 0;
                    }
                    case ET_NODE_OPERATION_SIN: {
                        et_delete(left);
                        et_make_constant_operand(tree, 0);
                    }
                    case ET_NODE_OPERATION_COS: {
                        et_delete(left);
                        et_make_constant_operand(tree, 1);
                    }
                    case ET_NODE_OPERATION_TG: {
                        et_delete(left);
                        et_make_constant_operand(tree, 0);
                    }
                    default: {}
                }
                return 0;
            }
            if (fabs(value - 1) < ET_EPS) {
                switch (et_get_operation(tree)) {
                    case ET_NODE_OPERATION_MUL: {
                        if (operand_type_left == ET_NODE_OPERAND_TYPE_VAR) {
                            *tree = *left;
                            free(left);
                            et_delete(right);
                        } else {
                            *tree = *right;
                            free(right);
                            et_delete(left);
                        }
                        return 0;
                    }
                    case ET_NODE_OPERATION_DIV: {
                        if (operand_type_left == ET_NODE_OPERAND_TYPE_VAR) {
                            *tree = *left;
                            et_delete(right);
                            free(left);
                        } else {
                            tree->value.operation = ET_NODE_OPERATION_MINV;
                            tree->left = right;
                            tree->right = NULL;
                            et_delete(left);
                        }
                        return 0;
                    }
                    case ET_NODE_OPERATION_POW: {
                        if (operand_type_left == ET_NODE_OPERAND_TYPE_VAR) {
                            et_delete(right);
                            *tree = *left;
                            free(left);
                        } else {
                            et_replace_with_constant(tree, 1);
                        }
                        return 0;
                    }
                    case ET_NODE_OPERATION_LN: {
                        et_delete(left);
                        et_make_constant_operand(tree, 0);
                    }
                    case ET_NODE_OPERATION_LOG: {
                        et_delete(left);
                        et_delete(right);
                        et_make_constant_operand(tree, 0);
                    }
                    default: {}
                }
                return 0;
            }
            if (fabs(value - M_PI) < ET_EPS) {
                switch (et_get_operation(tree)) {
                    case ET_NODE_OPERATION_SIN: {
                        et_delete(left);
                        et_make_constant_operand(tree, 0);
                    }
                    case ET_NODE_OPERATION_COS: {
                        et_delete(left);
                        et_make_constant_operand(tree, -1);
                    }
                    case ET_NODE_OPERATION_TG: {
                        et_delete(left);
                        et_make_constant_operand(tree, 0);
                    }
                    default: {}
                }
                return 0;
            }
            if (fabs(value - M_E) < ET_EPS) {
                switch (et_get_operation(tree)) {
                    case ET_NODE_OPERATION_LN: {
                        et_make_constant_operand(tree, 1);
                    }
                    case ET_NODE_OPERATION_LOG: {
                        if (type_left == ET_NODE_OPERAND_TYPE_VAR) {
                            et_delete(right);
                            tree->value.operation = ET_NODE_OPERATION_LN;
                        }
                    }
                    default: {}
                }
                return 0;
            }
        }
    }

    if (!left || !right) {
        return 0;
    }

    if (et_is_equal(left, right)) {
        switch (operation) {
            case ET_NODE_OPERATION_ADD: {
                et_replace_with_constant(tree->left, 2);
                tree->value.operation = ET_NODE_OPERATION_MUL;
                return 0;
            }
            case ET_NODE_OPERATION_MUL: {
                et_replace_with_constant(tree->right, 2);
                tree->value.operation = ET_NODE_OPERATION_POW;
                return 0;
            }
            case ET_NODE_OPERATION_SUB: {
                et_delete(tree->left);
                et_delete(tree->right);
                et_make_constant_operand(tree, 0);
                return 0;
            }
            case ET_NODE_OPERATION_DIV: {
                et_delete(tree->left);
                et_delete(tree->right);
                et_make_constant_operand(tree, 1);
                return 0;
            }
            case ET_NODE_OPERATION_LOG: {
                et_replace_with_constant(tree, 1);
                return 0;
            }
            default: {}
        }
    }

    if (operation != ET_NODE_OPERATION_MUL && operation != ET_NODE_OPERATION_DIV) {
        return 0;
    }

    int pow_left = et_get_operation(left) == ET_NODE_OPERATION_POW;
    int pow_right = et_get_operation(right) == ET_NODE_OPERATION_POW;
    if (!pow_left && !pow_right) {
        return 0;
    }
    et *base_left = pow_left ? left->left : left;
    et *base_right = pow_right ? right->left : right;
    double degree_left = 1, degree_right = 1;
    if (!base_left || !et_is_equal(base_left, base_right) ||
        (pow_left && et_get_value(left->right, &degree_left)) ||
        (pow_right && et_get_value(right->right, &degree_right))) {
        return 0;
    }

    double degree = operation == ET_NODE_OPERATION_MUL ? degree_left + degree_right : degree_left - degree_right;
    if (degree == 0) {
        et_replace_with_constant(tree, 1);
        return 0;
    }

    et *power = pow_left ? left : right;
    et_delete(pow_left ? right : left);
    *tree = *power;
    free(power);
    if (degree == 1) {
        et *new_left = tree->left;
        et_delete(tree->right);
        *tree = *new_left;
        free(new_left);
    } else {
        et_make_constant_operand(tree->right, degree);
    }
    return 0;
}

int et_build_from_string(const char *str, et **tree, trie **variables) {
    if (variables) *variables = NULL;
    if (!tree) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    *tree = NULL;
    if (!str) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    char *operators = (char *)malloc(strlen(str) + 1);
    if (!operators) {
        return ET_ERROR_NO_MEMORY;
    }
    stack_t *values = NULL;
    trie *names = NULL;
    if (variables && trie_create(&names, 0, 0)) {
        free(operators);
        return ET_ERROR_NO_MEMORY;
    }
    int code = et_parse(str, operators, &values, names);
    free(operators);
    if (code) {
        trie_delete(names);
        while (!stack_is_empty(values)) {
            et_delete(stack_pop(&values));
        }
        return code;
    }

    et *root = stack_pop(&values);
    code = et_reduce(root);
    if (code) {
        trie_delete(names);
        et_delete(root);
        return code;
    }
    if (variables) *variables = names;
    *tree = root;
    return 0;
}

int et_build_from_file(FILE *file, et **tree) {
    if (!tree) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    *tree = NULL;
    if (!file) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    char s[ET_MAX_AMOUNT_OF_SYMBOLS_IN_EXPRESSION];
    if (!fgets(s, ET_MAX_AMOUNT_OF_SYMBOLS_IN_EXPRESSION, file)) {
        return ET_ERROR_WRONG_FILE;
    }
    return et_build_from_string(s, tree, NULL);
}

int et_calculate(et *tree, trie *vars, double *value) {
    if (!vars || !value) {
        return ET_ERROR_NULL_ARGUMENT;
    }

    if (!tree) {
        return ET_OK;
    }

    int code = 0;
    if (et_get_node_type(tree) == ET_NODE_TYPE_OPERAND) {
        if (et_get_operand_type(tree) == ET_NODE_OPERAND_TYPE_VAL) {
            code = et_get_value(tree, value);
        } else {
            code = trie_get(vars, tree->value.operand.value.var, value);
        }
        return code ? code : et_is_allowed_value(*value);
    }

    double res_left = 0, res_right = 0;
    code = et_calculate(tree->left, vars, &res_left);
    if (code) {
        return code;
    }
    code = et_calculate(tree->right, vars, &res_right);
    if (code) {
        return code;
    }
    code = et_is_allowed_operation(et_get_operation(tree), res_left, res_right);
    if (code) {
        return code;
    }
    *value = et_perform_operation(et_get_operation(tree), res_left, res_right);
    return et_is_allowed_value(*value);
}
