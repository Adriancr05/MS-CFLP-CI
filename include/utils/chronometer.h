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

#ifndef CHRONOMETER_H
#define CHRONOMETER_H

#include <chrono>
#include <string>
#include <iostream>

// Measures execution time with microsecond precision using high-resolution clock.
class Chronometer {
 public:
  Chronometer() : running_(false) {}
  void start();
  void stop();
  void restart();
  long long get_time() const;
 private:
  std::chrono::high_resolution_clock::time_point start_;
  std::chrono::high_resolution_clock::time_point end_;
  bool running_;
};

#endif  // CHRONOMETER_H
