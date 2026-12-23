#include "et.h"
#include "stack.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

const int ET_MAX_AMOUNT_OF_SYMBOLS_IN_EXPRESSION = 5000;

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

int et_build_from_string(const char *str, et **tree, trie **variables) {
    if (variables) {
        *variables = NULL;
    } else {
        return ET_ERROR_NULL_ARGUMENT;
    }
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
    if (trie_create(&names, 0, 0)) {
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
