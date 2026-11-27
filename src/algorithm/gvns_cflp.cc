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

#include "../../include/algorithm/gvns_cflp.h"

// Constructor
GVNS_CFLP::GVNS_CFLP(const alg_params& params) : params_(params) {}

// Runs the GVNS loop.
Solution* GVNS_CFLP::solve(const Instance* instance) const {
  const CFLPInstance* inst = dynamic_cast<const CFLPInstance*>(instance);
  CFLPSolution* best = GRASP_CFLP(params_).constructive_phase(inst);
  best = LocalSearch::rvnd(best, inst);
  for (int i = 0; i < params_.iterations; i++) {
    int k = 1;
    while (k <= params_.k_max) {
      CFLPSolution* candidate = shaking(best, inst, k);
      candidate = LocalSearch::apply(params_.gvns_local_search, candidate, inst, params_);
      if (candidate->is_better(best)) {
        delete best;
        best = candidate;
        k = 1;
      } else {
        delete candidate;
        k++;
      }
    }
  }
  return best;
}

// Returns a copy of the solution after applying up to k random feasible demand transfers.
CFLPSolution* GVNS_CFLP::shaking(const CFLPSolution* solution, const CFLPInstance* instance, int k) const {
  CFLPSolution* perturbed = new CFLPSolution(*solution);
  for (int i = 0; i < k; i++) {
    if (!random_shift(perturbed, instance)) break;
  }
  return perturbed;
}

// Applies a random feasible demand transfer of any client from one open facility to another.
bool GVNS_CFLP::random_shift(CFLPSolution* solution, const CFLPInstance* instance) {
  std::mt19937& gen = Random::generator();

  const int num_facilities = instance->get_num_facilities();
  const int num_clients = instance->get_num_clients();
  const std::vector<short>& supply_costs = instance->get_supply_costs();
  const std::vector<short>& facilities_costs = instance->get_facilities_costs();
  const std::vector<short>& demand = instance->get_clients_demand();
  const std::vector<std::vector<short>>& incompatibilities = instance->get_incompatibilities();

  std::vector<std::vector<std::pair<short, double>>>& facilities_of = solution->get_facilities_of();
  std::vector<std::vector<std::pair<short, double>>>& clients_of = solution->get_clients_of();
  std::vector<short>& residual_capacities = solution->get_residual_capacities();
  std::vector<bool>& open = solution->get_open();
  std::vector<std::vector<short>>& incomp_count = solution->get_incomp_count();

  // Iterate clients in random order
  std::vector<int> clients(num_clients);
  std::iota(clients.begin(), clients.end(), 0);
  std::shuffle(clients.begin(), clients.end(), gen);

  // Iterate destination facilities in random order
  std::vector<int> dest_facs(num_facilities);
  std::iota(dest_facs.begin(), dest_facs.end(), 0);
  std::shuffle(dest_facs.begin(), dest_facs.end(), gen);

  // Scan the neighbourhood: first feasible move in random order.
  int move_i  = -1;
  int move_j1 = -1;
  int move_j2 = -1;
  short move_units = 0;   // integer amount to transfer

  for (int i : clients) {
    if (move_i != -1) break;
    for (int fi = 0; fi < (int)facilities_of[i].size(); fi++) {
      if (move_i != -1) break;
      short  j1 = facilities_of[i][fi].first;
      double frac1 = facilities_of[i][fi].second;
      
      if (frac1 < 1e-9) continue;

      // Calculate the integer number of units client i has in j1
      short units_in_j1 = static_cast<short>(frac1 * demand[i] + 0.5);
      if (units_in_j1 <= 0) continue;

      for (int j2 : dest_facs) {
        if (!open[j2] || j2 == j1) continue;
        if (incomp_count[i][j2] > 0) continue;
        if (residual_capacities[j2] <= 0) continue;
        
        // Maximum amount that can be transferred (integer number of units)
        short transfer_units = std::min(units_in_j1, residual_capacities[j2]);
        if (transfer_units < 1) continue;  // at least 1 unit
        
        // First feasible move (without checking improvement)
        move_i = i;
        move_j1 = j1;
        move_j2 = j2;
        move_units = transfer_units;
        break;
      }
    }
  }

  // No feasible move found.
  if (move_i == -1) return false;

  // Apply the move using the exact number of units
  double move_frac = static_cast<double>(move_units) / demand[move_i];

  // Update the fraction in j1 (facilities_of[move_i])
  bool j1_removed = false;
  for (auto it = facilities_of[move_i].begin(); it != facilities_of[move_i].end(); ++it) {
    if (it->first == move_j1) {
      it->second -= move_frac;
      if (it->second < 1e-9) {
        facilities_of[move_i].erase(it);
        j1_removed = true;
      }
      break;
    }
  }

  // Update or add the fraction in j2
  bool j2_already_present = false;
  for (auto& [j, frac] : facilities_of[move_i]) {
    if (j == move_j2) { 
      frac += move_frac; 
      j2_already_present = true; 
      break; 
    }
  }
  if (!j2_already_present) {
    facilities_of[move_i].push_back({ (short)move_j2, move_frac });
  }

  // Reflect the change in clients_of[j1]
  bool client_removed_from_j1 = false;
  for (auto it = clients_of[move_j1].begin(); it != clients_of[move_j1].end(); ++it) {
    if (it->first == move_i) {
      it->second -= move_frac;
      if (it->second < 1e-9) {
        clients_of[move_j1].erase(it);
        client_removed_from_j1 = true;
      }
      break;
    }
  }

  // Reflect the change in clients_of[j2]
  bool client_added_to_j2 = false;
  for (auto& [c, frac] : clients_of[move_j2]) {
    if (c == move_i) { 
      frac += move_frac; 
      client_added_to_j2 = true; 
      break; 
    }
  }
  if (!client_added_to_j2) {
    clients_of[move_j2].push_back({ (short)move_i, move_frac });
  }

  // Update residual capacities (integer units)
  residual_capacities[move_j1] += move_units;
  residual_capacities[move_j2] -= move_units;

  // Update incompatibility counters
  if (j1_removed || client_removed_from_j1) {
    for (short incompat : incompatibilities[move_i]) {
      if (incomp_count[incompat][move_j1] > 0) {
        incomp_count[incompat][move_j1]--;
      }
    }
  }

  if (!j2_already_present) {
    for (short incompat : incompatibilities[move_i]) {
      incomp_count[incompat][move_j2]++;
    }
  }

  solution->recalculate_costs(facilities_costs, supply_costs, demand, num_facilities);
  return true;
}
