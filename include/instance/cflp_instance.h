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

#ifndef CFLP_INSTANCE_H
#define CFLP_INSTANCE_H

#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <stdexcept>

#include "instance.h"

// Holds all data for a MS-CFLP-CI instance parsed from a .dzn file.
class CFLPInstance: public Instance {
 public:
  explicit CFLPInstance(const std::string&);
  
  inline const std::vector<short>& get_facilities_capacities() const { return facilities_capacities_; }
  inline const std::vector<short>& get_facilities_costs() const { return facilities_costs_; }
  inline const std::vector<short>& get_clients_demand() const { return clients_demand_; }
  inline const std::vector<short>& get_supply_costs() const { return supply_costs_; }
  inline const std::vector<std::vector<short>>& get_incompatibilities() const { return incompatibilities_; }

  inline int get_num_facilities() const { return num_facilities_; }
  inline int get_num_clients() const { return num_clients_; }

 private:
  int num_facilities_ = 0;
  int num_clients_ = 0;

  std::vector<short> facilities_capacities_;
  std::vector<short> facilities_costs_;
  std::vector<short> clients_demand_;
  std::vector<short> supply_costs_;
  std::vector<std::vector<short>> incompatibilities_;
};

#endif  // CFLP_INSTANCE_H
