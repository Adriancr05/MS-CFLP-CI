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

#ifndef ALG_PARAMS_H
#define ALG_PARAMS_H

#include <random>

// Local search strategies that can be used as the improvement phase of GRASP and GVNS.
enum class LocalSearchType { VND, RVND, VND_RL };

// Stores every parameter needed by the MS-CFLP-CI algorithms.
struct alg_params {
  // Random number generator seed (a random one is drawn unless it is given).
  unsigned int seed = std::random_device{}();

  // Constructive phase (Greedy and GRASP): extra facilities opened as slack for incompatibilities.
  int slack = 5;

  // GRASP and GVNS: number of iterations of the main loop.
  int iterations = 1000;

  // GRASP: size of the Restricted Candidate List and improvement phase.
  int rcl_size = 10;
  LocalSearchType grasp_local_search = LocalSearchType::RVND;

  // GVNS: maximum shaking intensity and improvement phase.
  int k_max = 3;
  LocalSearchType gvns_local_search = LocalSearchType::VND_RL;

  // VND-RL: learning rate, exploration probability and initial Q-value of each operator.
  double alpha = 0.2;
  double epsilon = 0.1;
  double initial_q = 0.5;
};

#endif  // ALG_PARAMS_H
