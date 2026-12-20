#pragma once

#include "et.h"

struct stack_node {
  et *value;
  struct stack_node *next;
};

typedef struct stack_node stack_t;

void stack_push(stack_t **stack, et *value);

et* stack_pop(stack_t **stack);

int stack_is_empty(stack_t *stack);

et* stack_top(stack_t *stack);
