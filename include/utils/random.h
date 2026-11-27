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

#ifndef RANDOM_H
#define RANDOM_H

#include <random>

// Single random number generator shared by every algorithm, so that a seed makes a run reproducible.
class Random {
 public:
  static std::mt19937& generator();
  static void set_seed(unsigned int);
};

#endif  // RANDOM_H
