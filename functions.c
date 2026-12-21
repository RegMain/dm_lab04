#include "functions.h"
#include "et.h"
#include <float.h>
#include <math.h>
#include <string.h>


int differentiate(et **tree, char *variable) {
    if (!tree || !variable || !*tree) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    et_node_value value;
    et *node;
    value.operation = ET_NODE_OPERATION_DIF;
    int code = et_create(&node, ET_NODE_TYPE_OPERATION, value);
    if (code) {
        return code;
    }

    value.operand.type = ET_NODE_OPERAND_TYPE_VAR;
    value.operand.value.var = strdup(variable);
    code = et_create(&node->right, ET_NODE_TYPE_OPERAND, value);
    if (code) {
        return code;
    }
    node->left = *tree;
    *tree = node;
    return et_reduce(node);
}

int find_first_n_of_sequence(char *func, char *variable, int is_exponent, size_t n, double array[n]) {
    if (!func || !array || !n || !variable) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    et *tree = NULL;
    trie *vars = NULL;
    int code = et_build_from_string(func, &tree, &vars);
    if (code) {
        return code;
    }
    code = trie_set(vars, variable, 0);
    if (!code) code = et_calculate(tree, vars, &array[0]);
    double exp = 1;
    for (size_t i = 1; !code && i < n; ++i) {
        code = differentiate(&tree, variable);
        if (code) break;
        code = et_calculate(tree, vars, &array[i]);
        if (code) break;
        if (!is_exponent) {
            array[i] /= exp;
        }
        exp *= i + 1;
    }
    et_delete(tree);
    trie_delete(vars);
    return code;
}

int zeta_even(int k, double *result) {
    if (!result) return ET_ERROR_NULL_ARGUMENT;
    if (k < 1) return ET_ERROR_EXPECTED_VALUE;

    long double b[k + 1];
    b[1] = 1.0L / 12.0L;
    for (int n = 2; n <= k; ++n) {
        long double sum = 0.0L;
        for (int j = 1; j < n; ++j) sum += b[j] * b[n - j];
        b[n] = sum / (2 * n + 1);
    }
    *result = (double)(b[k] * powl(2.0L * M_PI, 2 * k) / 2.0L);
    return ET_OK;
}

int zeta3(double *result, double *error_bound) {
    if (!result || !error_bound) {
        return ET_ERROR_NULL_ARGUMENT;
    }
    int N = 8;
    double h[N + 1]; // H_0 ... H_N
    int code = find_first_n_of_sequence("-ln(1-x)/(1-x)", "x", 0, N + 1, h);
    if (code) {
        return code;
    }

    double sum = 0;
    for (int n = 1; n <= N; ++n) {
        sum += h[n] / (n * n);
    }
    *result = sum / 2;
    *error_bound = (h[N] + 1) / (2 * N);
    return ET_OK;
}
