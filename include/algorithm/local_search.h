/**
 * Universidad de La Laguna
 * Escuela Superior de Ingeniería y Tecnología
 * Grado en Ingeniería Informática
 * Diseño y Análisis de Algoritmos
 * Práctica 5 - MS-CFLP-CI
 *
 * @author Adrián Castro Rodríguez
 * @since Apr 28 2026
 */

#ifndef LOCAL_SEARCH_H
#define LOCAL_SEARCH_H

#include <array>
#include <vector>
#include <random>
#include <numeric>
#include <algorithm>

#include "alg_params.h"
#include "../utils/random.h"
#include "../instance/cflp_instance.h"
#include "../solution/cflp_solution.h"

// Provides greedy local search operators to improve MS-CFLP-CI solutions by neighborhood exploration.
// Every operator applies at most one improving move, modifying the given solution in place.
class LocalSearch {
 public:
  static CFLPSolution* apply(LocalSearchType, CFLPSolution*, const CFLPInstance*, const alg_params&);
  static CFLPSolution* vnd(CFLPSolution*, const CFLPInstance*);
  static CFLPSolution* rvnd(CFLPSolution*, const CFLPInstance*);
  static CFLPSolution* vnd_rl(CFLPSolution*, const CFLPInstance*, double, double, double);
  static CFLPSolution* shift(CFLPSolution*, const CFLPInstance*);
  static CFLPSolution* swap_clients(CFLPSolution*, const CFLPInstance*);
  static CFLPSolution* swap_facilities(CFLPSolution*, const CFLPInstance*);
  static CFLPSolution* incompatibility_elimination(CFLPSolution*, const CFLPInstance*);
};

#endif  // LOCAL_SEARCH_H
