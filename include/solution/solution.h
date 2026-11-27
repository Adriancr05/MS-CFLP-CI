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

#ifndef SOLUTION_H
#define SOLUTION_H

#include "../instance/instance.h"

// Abstract base class that all specific solution types must inherit from.
class Solution {
 public:
  virtual ~Solution() = default;
  virtual bool is_better(const Solution*) const = 0;
  virtual bool check_solution(const Instance*) const = 0;
};

#endif  // SOLUTION_H
