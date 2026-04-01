#include "application.h"
#include "cover.h"
#include "handle.h"
#include "kissat.h"
#include "print.h"

#include <assert.h>
#include <stdbool.h>
#include <string.h>   // strncmp

static const char *extract_decision_path_from_argv (int *argc, char ***argv) {
  // Parser: --decision-file=PATH
  char **av = *argv;
  int ac = *argc;
  const char *path = 0;
  int w = 0;
  for (int r = 0; r < ac; r++) {
    const char *a = av[r];
    if (!strncmp(a, "--decision-file=", 16)) {
      path = a + 16;
      continue;
    }
    av[w++] = av[r];
  }
  av[w] = 0;
  *argc = w;
  return path;
}

static const char *extract_init_phase_path_from_argv (int *argc, char ***argv) {
  // Parser: --init-phase-file=PATH 
  char **av = *argv;
  int ac = *argc;
  const char *path = 0;
  int w = 0;
  for (int r = 0; r < ac; r++) {
    const char *a = av[r];
    if (!strncmp(a, "--init-phase-file=", 18)) {
      path = a + 18;
      continue;            
    }
    av[w++] = av[r];
  }
  av[w] = 0;
  *argc = w;
  return path;
}

static const char *extract_rbg_clause_path_from_argv (int *argc, char ***argv) {
  char **av = *argv;
  int ac = *argc;
  const char *path = 0;
  int w = 0;
  for (int r = 0; r < ac; r++) {
    const char *a = av[r];
    if (!strncmp (a, "--rbg-learned-clause-file=", 26)) {
      path = a + 26;
      continue;
    }
    av[w++] = av[r];
  }
  av[w] = 0;
  *argc = w;
  return path;
}

static const char *extract_rbg_vsids_path_from_argv (int *argc, char ***argv) {
  char **av = *argv;
  int ac = *argc;
  const char *path = 0;
  int w = 0;
  for (int r = 0; r < ac; r++) {
    const char *a = av[r];
    if (!strncmp (a, "--rbg-vsids-bump-file=", 22)) {
      path = a + 22;
      continue;
    }
    av[w++] = av[r];
  }
  av[w] = 0;
  *argc = w;
  return path;
}

static bool extract_rbg_no_bump_from_argv (int *argc, char ***argv) {
  char **av = *argv;
  int ac = *argc;
  bool enabled = false;
  int w = 0;
  for (int r = 0; r < ac; r++) {
    const char *a = av[r];
    if (!strcmp (a, "--rbg-no-bump")) {
      enabled = true;
      continue;
    }
    av[w++] = av[r];
  }
  av[w] = 0;
  *argc = w;
  return enabled;
}
static kissat *volatile solver;

// clang-format off

static void
kissat_signal_handler (int sig)
{
  kissat_signal (solver, "caught", sig);
  kissat_print_statistics (solver);
  kissat_signal (solver, "raising", sig);
#ifdef QUIET
  (void) sig;
#endif
  FLUSH_COVERAGE (); } // Keep this '}' in the same line!

// clang-format on

static volatile bool ignore_alarm = false;

static void kissat_alarm_handler (void) {
  if (ignore_alarm)
    return;
  assert (solver);
  kissat_terminate (solver);
}

#ifndef NDEBUG
extern int kissat_dump (kissat *);
#endif

#include "error.h"
#include "random.h"
#include <strings.h>

int main (int argc, char **argv) {
  int res;
  solver = kissat_init ();
  kissat_init_alarm (kissat_alarm_handler);
  kissat_init_signal_handler (kissat_signal_handler);
  // Parsing --init-phase-file=path 
  const char *init_phase_path = extract_init_phase_path_from_argv(&argc, &argv);
  
  if (init_phase_path) {
    kissat_set_init_phase_file(solver, init_phase_path);  
  }
  const char *decision_path = extract_decision_path_from_argv(&argc, &argv);
  if (decision_path) {
    kissat_set_decision_file(solver, decision_path);
    kissat_message(solver, "decision-file: option set to '%s'", decision_path);
  }
  const char *rbg_clause_path = extract_rbg_clause_path_from_argv (&argc, &argv);
  if (rbg_clause_path) {
    kissat_set_rbg_learned_clause_file (solver, rbg_clause_path);
    kissat_message (solver, "rbg-learned-clause-file: option set to '%s'",
                    rbg_clause_path);
  }
  const char *rbg_vsids_path = extract_rbg_vsids_path_from_argv (&argc, &argv);
  if (rbg_vsids_path) {
    kissat_set_rbg_vsids_bump_file (solver, rbg_vsids_path);
    kissat_message (solver, "rbg-vsids-bump-file: option set to '%s'",
                    rbg_vsids_path);
  }
  const bool rbg_no_bump = extract_rbg_no_bump_from_argv (&argc, &argv);
  if (rbg_no_bump) {
    kissat_set_rbg_no_bump (solver, 1);
    kissat_message (solver, "rbg-no-bump: option enabled");
  }
  res = kissat_application (solver, argc, argv);
  kissat_reset_signal_handler ();
  ignore_alarm = true;
  kissat_reset_alarm ();
  kissat_release (solver);
#ifndef NDEBUG
  if (!res)
    return kissat_dump (0);
#endif
  return res;
}
