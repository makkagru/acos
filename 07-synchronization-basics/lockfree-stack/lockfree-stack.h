#pragma once

#include <stdint.h>
#include <stdatomic.h>
#include <stdlib.h>

typedef struct lfstack_n {
  uintptr_t value;
  struct lfstack_n *next;
} lfstack_node_t;

typedef struct lfstack {
  _Atomic(lfstack_node_t *) head;
} lfstack_t;

int lfstack_init(lfstack_t *stack) {
  if (!stack) return 1;
  atomic_store(&stack->head, NULL);
  return 0;
}

int lfstack_push(lfstack_t *stack, uintptr_t value) {
  if (!stack) return 1;
  
  lfstack_node_t *new_n = (lfstack_node_t *)malloc(sizeof(lfstack_node_t));
  if (!new_n) return 1;
  new_n->value = value;
  
  lfstack_node_t *old = atomic_load_explicit(&stack->head, memory_order_relaxed);
  
  do {
    new_n->next = old;
  } while (!atomic_compare_exchange_weak(&stack->head, &old, new_n));
  
  return 0;
}

int lfstack_pop(lfstack_t *stack, uintptr_t *value) {
  if (!stack || !value) return 1;
    lfstack_node_t *old = atomic_load(&stack->head);;
  do {
    if (old == NULL) {
      *value = 0;
      return 0;
    }
  } while (!atomic_compare_exchange_weak(&stack->head, &old, old->next));
  *value = old->value;
  free(old); 
  return 0;
}

int lfstack_destroy(lfstack_t *stack) {
  if (!stack) return 1;
  lfstack_node_t *curr = atomic_load_explicit(&stack->head, memory_order_relaxed);
  while (curr != NULL) {
      lfstack_node_t *tmp = curr;
      curr = curr->next;
      free(tmp);
  }  
  return 0;
}