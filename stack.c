#include "stack.h"
#include <stdlib.h>

void stack_push(stack_t **stack, et *value) {
  stack_t *ptr;
  ptr = (stack_t *)malloc(sizeof(stack_t));
  if (ptr != NULL) {
    ptr->value = value;
    ptr->next = *stack;
    *stack = ptr;
  }
}

et* stack_pop(stack_t **stack) {
  if (!stack || !*stack) return NULL;
  stack_t *temp;
  et *pop_value;
  temp = *stack;
  pop_value = (*stack)->value;
  *stack = (*stack)->next;
  free(temp);
  return pop_value;
}

int stack_is_empty(stack_t *stack) {
  return (stack == NULL);
}

et* stack_top(stack_t *stack) {
  if (stack_is_empty(stack)) return NULL;
  return (stack->value);
}
