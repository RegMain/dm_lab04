#pragma once
#include "et.h"

int zeta3(double *result, double *error_bound);

int zeta_even(int k, double *result);

int differentiate(et **tree, char *variable);

int find_first_n_of_sequence(char *func, char *variable, int is_exponent, size_t n, double array[n]);
