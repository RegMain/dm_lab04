#include "et.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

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
