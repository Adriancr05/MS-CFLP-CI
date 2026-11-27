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

#ifndef CFLP_SOLUTION_H
#define CFLP_SOLUTION_H

#include <cmath>
#include <vector>
#include <iomanip>
#include <algorithm>
#include <iostream>

#include "solution.h"
#include "../instance/cflp_instance.h"

// Represents a complete solution to the MS-CFLP-CI including costs, open facilities, and client assignments.
class CFLPSolution: public Solution {
 public:
  CFLPSolution(
    const int,
    const int,
    const int,
    const std::vector<bool>&,
    const std::vector<short>&,
    const std::vector<std::vector<std::pair<short, double>>>&,
    const std::vector<std::vector<std::pair<short, double>>>&,
    const std::vector<std::vector<short>>&
  );

  inline int get_fixed_cost() const { return fixed_cost_; }
  inline int get_transport_cost() const { return transport_cost_; }
  inline int get_total_cost() const { return total_cost_; }

  inline const std::vector<bool>& get_open() const { return open_; }
  inline std::vector<bool>& get_open() { return open_; }

  inline const std::vector<short>& get_residual_capacities() const { return residual_capacities_; }
  inline std::vector<short>& get_residual_capacities() { return residual_capacities_; }

  inline const std::vector<std::vector<std::pair<short, double>>>& get_facilities_of() const { return facilities_of_; }
  inline std::vector<std::vector<std::pair<short, double>>>& get_facilities_of() { return facilities_of_; }

  inline const std::vector<std::vector<std::pair<short, double>>>& get_clients_of() const { return clients_of_; }
  inline std::vector<std::vector<std::pair<short, double>>>& get_clients_of() { return clients_of_; }

  inline const std::vector<std::vector<short>>& get_incomp_count() const { return incomp_count_; }
  inline std::vector<std::vector<short>>& get_incomp_count() { return incomp_count_; }

  void recalculate_costs(const std::vector<short>&, const std::vector<short>&, const std::vector<short>&, int);

  bool is_better(const Solution*) const override;
  bool check_solution(const Instance*) const override;
  int count_violated_incompatibilities(const CFLPInstance*) const;
  void print(const CFLPInstance*, long long, std::ostream& = std::cout) const;
  void print_assignment(const CFLPInstance*, std::ostream&) const;

 private:
  int fixed_cost_;
  int transport_cost_;
  int total_cost_;

  std::vector<bool>  open_;
  std::vector<short> residual_capacities_;
  std::vector<std::vector<std::pair<short, double>>> facilities_of_;
  std::vector<std::vector<std::pair<short, double>>> clients_of_;
  std::vector<std::vector<short>> incomp_count_;
};

#endif  // CFLP_SOLUTION_H
