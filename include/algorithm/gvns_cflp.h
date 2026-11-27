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

#ifndef GVNS_CFLP_H
#define GVNS_CFLP_H

#include <vector>
#include <random>
#include <numeric>
#include <algorithm>

#include "algorithm.h"
#include "alg_params.h"
#include "grasp_cflp.h"
#include "local_search.h"
#include "../utils/random.h"
#include "../instance/cflp_instance.h"
#include "../solution/cflp_solution.h"

// GVNS metaheuristic for MS-CFLP-CI: random shift shaking followed by a VND improvement phase.
class GVNS_CFLP : public Algorithm {
 public:
  explicit GVNS_CFLP(const alg_params& = alg_params());
  Solution* solve(const Instance*) const override;
 private:
  alg_params params_;
  CFLPSolution* shaking(const CFLPSolution*, const CFLPInstance*, int) const;
  static bool random_shift(CFLPSolution*, const CFLPInstance*);
};

#endif  // GVNS_CFLP_H
