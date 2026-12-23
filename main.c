#include "functions.h"
#include "et.h"
#include "trie.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


int main(void) {
  char expression[5002], var[101];
  int mode, code = ET_OK;
  double result;

  printf("Выберите режим:\n1) Значение выражения\n2) Первые члены последовательности\n3) Дзета(2k)\n4) Дзета(3)\n");
  if (scanf("%d", &mode) != 1 || mode < 1 || mode > 4) {
      return 301;
  }

  if (mode == 1 || mode == 2) {
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {}
    printf("Введите выражение (не более 5 тысяч символов):\n");
    if (!fgets(expression, sizeof(expression), stdin)) {
        return 1;
    }
    expression[strcspn(expression, "\n")] = '\0';
    if (strlen(expression) > 5000) {
      fprintf(stderr, "Выражение длиннее 5000 символов\n");
      return 302;
    }
  }

  if (mode == 1) {
    et *tree = NULL;
    trie *vars = NULL;
    double value;
    code = et_build_from_string(expression, &tree, &vars);
    if (!code) {
      printf("Введите значения используемых переменных (при необходимости)\nФормат: x 5, длина имени не более 100 символов\nВведите ! для окончания ввода\n");
    }
    while (!code && scanf("%100s", var) == 1) {
      if (!strcmp(var, "!")) {
          break;
      }
      if (scanf("%lf", &value) != 1) {
        code = ET_ERROR_SYNTAX;
        break;
      }
      code = trie_set(vars, var, value);
    }
    if (!code) {
        code = et_calculate(tree, vars, &result);
    }
    if (!code) {
        printf("%s = %g\n", expression, result);
    }
    et_delete(tree);
    trie_delete(vars);
  } else if (mode == 2) {
    int is_exponent, n;
    printf("Введите имя переменной (не более 100 символов):\n");
    if (scanf("%100s", var) != 1) {
        return 1;
    }
    printf("Тип производящей функции: 0 — обычная, 1 — экспоненциальная:\n");
    if (scanf("%d", &is_exponent) != 1 || (is_exponent != 0 && is_exponent != 1)) {
        return 1;
    }
    printf("Введите количество членов последовательности:\n");
    if (scanf("%d", &n) != 1 || n < 1) {
        return 1;
    }
    double *array = calloc(n, sizeof *array);
    if (!array) {
        return ET_ERROR_NO_MEMORY;
    }
    code = find_first_n_of_sequence(expression, var, is_exponent, n, array);
    if (!code) {
      for (int i = 0; i < n; ++i) printf("%g%c", array[i], i == n - 1 ? '\n' : ' ');
    }
    free(array);
  } else if (mode == 3) {
    int k;
    printf("Введите натуральное k:\n");
    if (scanf("%d", &k) != 1) return 1;
    code = zeta_even(k, &result);
    if (!code) {
        printf("Дзета(2 * %d) = %.16g\n", k, result);
    }
  } else {
    double error_bound;
    code = zeta3(&result, &error_bound);
    if (!code) {
        printf("Дзета(3) ≈ %.16g, погрешность не более %g\n", result, error_bound);
    }
  }
  if (code) {
      fprintf(stderr, "Ошибка: %d\n", code);
  }
  return code;
}
