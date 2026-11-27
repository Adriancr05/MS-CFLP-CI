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

#include "../../include/instance/cflp_instance.h"

// Parses a .dzn file and populates all instance data fields.
CFLPInstance::CFLPInstance(const std::string& filename) {
  std::ifstream file(filename);
  if (!file.is_open()) throw std::runtime_error("Error opening " + filename);
  std::string line;
  std::string content;
  while (std::getline(file, line)) content += line + " ";
  file.close();

  std::replace(content.begin(), content.end(), '[', ' ');
  std::replace(content.begin(), content.end(), ']', ' ');
  std::replace(content.begin(), content.end(), '|', ' ');
  std::replace(content.begin(), content.end(), ';', ' ');
  std::replace(content.begin(), content.end(), ',', ' ');

  std::istringstream iss(content);
  std::string token;
  int warehouses = 0;
  int stores = 0;
  int num_incompatibilities = 0;

  while (iss >> token) {
    if (token == "Warehouses") {
      iss >> token >> warehouses;
      facilities_capacities_.reserve(warehouses);
      facilities_costs_.reserve(warehouses);
      num_facilities_ = warehouses;
    } else if (token == "Stores") {
      iss >> token >> stores;
      clients_demand_.reserve(stores);
      num_clients_ = stores;
    } else if (token == "Capacity") {
      iss >> token;
      for (int i = 0; i < warehouses; i++) {
        short value;
        iss >> value;
        facilities_capacities_.push_back(value);
      }
    } else if (token == "FixedCost") {
      iss >> token;
      for (int i = 0; i < warehouses; i++) {
        short value;
        iss >> value;
        facilities_costs_.push_back(value);
      }
    } else if (token == "Goods") {
      iss >> token;
      for (int i = 0; i < stores; i++) {
        short value;
        iss >> value;
        clients_demand_.push_back(value);
      }
    } else if (token == "SupplyCost") {
      iss >> token;
      supply_costs_.reserve(warehouses * stores);
      for (int i = 0; i < warehouses; i++) {
        for (int j = 0; j < stores; j++) {
          short value;
          iss >> value;
          supply_costs_.push_back(value);
        }
      }
    } else if (token == "Incompatibilities") {
      iss >> token >> num_incompatibilities;
    } else if (token == "IncompatiblePairs") {
      iss >> token;
      incompatibilities_.resize(stores);
      for (int i = 0; i < num_incompatibilities; i++) {
        short first, second;
        iss >> first >> second;
        if (first < 1 || first > stores || second < 1 || second > stores) {
          throw std::runtime_error("Error in " + filename + ": invalid incompatible pair");
        }
        incompatibilities_[first - 1].push_back(second - 1);
        incompatibilities_[second - 1].push_back(first - 1);
      }
    }
  }

  // Validate that every section has been read.
  if (num_facilities_ <= 0 || num_clients_ <= 0 ||
      (int)facilities_capacities_.size() != num_facilities_ ||
      (int)facilities_costs_.size() != num_facilities_ ||
      (int)clients_demand_.size() != num_clients_ ||
      (int)supply_costs_.size() != num_facilities_ * num_clients_ || iss.bad()) {
    throw std::runtime_error("Error in " + filename + ": invalid or incomplete instance");
  }
  // Instances without incompatibilities still need one (empty) list per client.
  incompatibilities_.resize(num_clients_);
}
