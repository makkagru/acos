#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdbool.h>
#include "wait.h"

#define TARGET_EPS 1e-7

typedef double field_t;
typedef field_t func_t(field_t);

struct par_integrator;

typedef struct {
    struct par_integrator* integrator;
    size_t thread_idx;
    pthread_t thread_id;
    field_t part_res;
    char _pad[64];
} work_dt;

typedef struct par_integrator {
    size_t threads_num;
    work_dt* workers;
    func_t* func;
    field_t left;
    field_t right;
    _Atomic(uint32_t) task_generation;
    _Atomic(uint32_t) computation_finished;
    atomic_size_t threads_completed;
    atomic_bool shutdown;
} par_integrator_t;

field_t adaptive_simpson(func_t* f, field_t a, field_t b, field_t eps) {
  typedef struct { field_t a, b, S, eps; int depth; } Interval;

  field_t c = (a + b) / 2.0;
  field_t initial_S = (b - a) / 6.0 * (f(a) + 4.0 * f(c) + f(b));

  size_t cap = 256, top = 0;
  Interval *stack = malloc(cap * sizeof(Interval));
  stack[top++] = (Interval){ a, b, initial_S, eps, 20 };

  field_t result = 0.0;

  while (top > 0) {
      Interval it = stack[--top];
      field_t A = it.a, B = it.b, E = it.eps, S = it.S;
      int D = it.depth;
      field_t C = (A + B) / 2.0;

      field_t fA = f(A), fB = f(B), fC = f(C);
      field_t left_mid = (A + C) / 2.0, right_mid = (C + B) / 2.0;
      field_t left_S = (C - A) / 6.0 * (fA + 4.0 * f(left_mid) + fC);
      field_t right_S = (B - C) / 6.0 * (fC + 4.0 * f(right_mid) + fB);

      if (D <= 0 || fabs(left_S + right_S - S) <= 15.0 * E) {
          result += left_S + right_S + (left_S + right_S - S) / 15.0;
      } else {
          if (top + 2 >= cap) {
              cap *= 2;
              stack = realloc(stack, cap * sizeof(Interval));
          }
          stack[top++] = (Interval){ C, B, right_S, E / 2.0, D - 1 };
          stack[top++] = (Interval){ A, C, left_S, E / 2.0, D - 1 };
      }
  }

  free(stack);
  return result;
}

 void* worker(void* arg)  {
    work_dt* work = (work_dt*)arg;
    par_integrator_t* integr = work->integrator;
    uint32_t gen = 0;

    while (1)  {
        uint32_t current_gen =  atomic_load(&integr->task_generation);
        while (current_gen == gen) {
            if (atomic_load(&integr->shutdown)) return NULL;
            atomic_wait(&integr->task_generation, current_gen);
            current_gen = atomic_load(&integr->task_generation);
        }
        if (atomic_load(&integr->shutdown)) return NULL;
        gen = current_gen;

        field_t width = integr->right - integr->left;
        field_t heigt = width / (field_t)integr->threads_num;
        field_t left = integr->left + (field_t)work->thread_idx * heigt;
        field_t right = integr->left + (field_t)(work->thread_idx + 1) * heigt;
        
        if (work->thread_idx == integr->threads_num - 1)  {
            right = integr->right;
        }
        field_t target_eps = TARGET_EPS / (field_t)integr->threads_num;
        work->part_res = adaptive_simpson(integr->func, left, right, target_eps);
        size_t completed = atomic_fetch_add(&integr->threads_completed, 1) + 1;
        if (completed == integr->threads_num) {
            atomic_store(&integr->computation_finished, 1);
            atomic_notify_all(&integr->computation_finished);
        }
    }
    return NULL;
}

int par_integrator_init(par_integrator_t *work, size_t threads_num) {
    work->threads_num = threads_num;
    work->workers = (work_dt*)calloc(threads_num, sizeof(work_dt));

    atomic_init(&work->task_generation, 0);
    atomic_init(&work->computation_finished, 1);
    atomic_init(&work->threads_completed, 0);
    atomic_init(&work->shutdown, false);

    for (size_t i = 0; i < threads_num; ++i) {
        work->workers[i].integrator = work;
        work->workers[i].thread_idx = i;
        if (pthread_create(&work->workers[i].thread_id, NULL, worker, &work->workers[i]) != 0) {
            free(work->workers);
            return 1;
        }
    }
    return 0;
}

int par_integrator_start_calc(par_integrator_t *work, func_t *func, field_t left, field_t right) {
    work->func = func;
    work->left = left;
    work->right = right;
    atomic_store(&work->threads_completed, 0);
    atomic_store(&work->computation_finished, 0);
    atomic_fetch_add_explicit(&work->task_generation, 1, memory_order_release);
    atomic_notify_all(&work->task_generation);

    return 0;
}

int par_integrator_get_result(par_integrator_t *work, field_t *result) {
    atomic_wait(&work->computation_finished, 0);
    field_t total = 0.0;
    for (size_t i = 0; i < work->threads_num; ++i) {
        total += work->workers[i].part_res;
    }
    *result = total;

    return 0;
}

int par_integrator_destroy(par_integrator_t *work) {
    if (!work) return 1;
    atomic_store(&work->shutdown, true);
    atomic_fetch_add(&work->task_generation, 1);
    atomic_notify_all(&work->task_generation);
    for (size_t i = 0; i < work->threads_num; ++i) {
        pthread_join(work->workers[i].thread_id, NULL);
    }

    free(work->workers);
    return 0;
}