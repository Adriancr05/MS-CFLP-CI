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

#ifndef INSTANCE_H
#define INSTANCE_H

// Abstract base class that all specific problem instance types must inherit from.
class Instance {
 public:
  virtual ~Instance() = default;
};

#endif  // INSTANCE_H
