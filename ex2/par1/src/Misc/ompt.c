#define _GNU_SOURCE
#include <dlfcn.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <time.h>

#define NO_INST __attribute__((no_instrument_function))

static double t_prog_start = 0.0;
static double t_par_start = 0.0;
static double t_par_total = 0.0;
static int active_threads = 0;
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

static __thread int user_depth = 0;
static __thread int wait_stack[256];
static __thread int wait_sp = 0;
static __thread bool was_active = false;

NO_INST static inline double now(void) {
  struct timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return ts.tv_sec + ts.tv_nsec * 1e-9;
}

NO_INST static inline void sync_thread_state(void) {
  int floor = (wait_sp > 0) ? wait_stack[wait_sp - 1] : 0;
  bool is_active = (user_depth > floor);
  if (is_active == was_active)
    return;

  was_active = is_active;
  pthread_mutex_lock(&lock);
  double t = now();
  if (t_prog_start == 0.0)
    t_prog_start = t;

  if (is_active) {
    if (++active_threads == 2)
      t_par_start = t;
  } else {
    if (--active_threads == 1)
      t_par_total += t - t_par_start;
  }
  pthread_mutex_unlock(&lock);
}

NO_INST void __cyg_profile_func_enter(void *this_fn, void *call_site) {
  (void)this_fn;
  (void)call_site;
  user_depth++;
  sync_thread_state();
}

NO_INST void __cyg_profile_func_exit(void *this_fn, void *call_site) {
  (void)this_fn;
  (void)call_site;
  user_depth--;
  sync_thread_state();
}

NO_INST static inline void enter_wait(void) {
  if (wait_sp < 256)
    wait_stack[wait_sp++] = user_depth;
  sync_thread_state();
}

NO_INST static inline void exit_wait(void) {
  if (wait_sp > 0)
    wait_sp--;
  sync_thread_state();
}

NO_INST void GOMP_taskwait(void) {
  static void (*real_fn)(void) = NULL;
  if (!real_fn)
    real_fn = dlsym(RTLD_NEXT, "GOMP_taskwait");
  enter_wait();
  real_fn();
  exit_wait();
}

NO_INST void GOMP_taskgroup_end(void) {
  static void (*real_fn)(void) = NULL;
  if (!real_fn)
    real_fn = dlsym(RTLD_NEXT, "GOMP_taskgroup_end");
  enter_wait();
  real_fn();
  exit_wait();
}

NO_INST void GOMP_barrier(void) {
  static void (*real_fn)(void) = NULL;
  if (!real_fn)
    real_fn = dlsym(RTLD_NEXT, "GOMP_barrier");
  enter_wait();
  real_fn();
  exit_wait();
}

NO_INST __attribute__((destructor)) static void prof_fini(void) {
  pthread_mutex_lock(&lock);
  double t = now();
  if (active_threads >= 2)
    t_par_total += t - t_par_start;
  double total = t - t_prog_start;
  double seq = total - t_par_total;
  pthread_mutex_unlock(&lock);

  fprintf(stderr,
          "\n[Profile] Total: %.4fs | Sequential (<=1 active): %.4fs (%.2f%%) "
          "| Parallel (>=2 active): %.4fs (%.2f%%)\n",
          total, seq, (seq / total) * 100.0, t_par_total,
          (t_par_total / total) * 100.0);
}
