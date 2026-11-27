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

#include "../../include/utils/random.h"

// Returns the shared generator.
std::mt19937& Random::generator() {
  static std::mt19937 generator(std::random_device{}());
  return generator;
}

// Reseeds the shared generator.
void Random::set_seed(unsigned int seed) {
  generator().seed(seed);
}
