
#include "et.h"
#include <stdio.h>

int main(void) {
  const char *expression = "x * (y + 1) - x";
  et *tree = NULL;
  trie *vars = NULL;
  double result;

  int code = et_build_from_string(expression, &tree, &vars);
  if (!code) code = trie_set(vars, "x", 2);
  if (!code) code = trie_set(vars, "y", 3);
  if (!code) code = et_calculate(tree, vars, &result);

  if (code) {
    fprintf(stderr, "Ошибка: %d\n", code);
  } else {
    printf("x = 2, y = 3: %s = %g\n", expression, result);
  }
  et_delete(tree);
  trie_delete(vars);
  return code;
}
