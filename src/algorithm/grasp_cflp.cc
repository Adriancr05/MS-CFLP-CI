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

#include "../../include/algorithm/grasp_cflp.h"

// Constructor
GRASP_CFLP::GRASP_CFLP(const alg_params& params) : params_(params) {}

// Runs the GRASP loop, applying local search to each constructed solution and returning the best found.
Solution* GRASP_CFLP::solve(const Instance* instance) const {
  const CFLPInstance* cflp_instance = dynamic_cast<const CFLPInstance*>(instance);
  CFLPSolution* best_solution = nullptr;
  for (int i = 0; i < params_.iterations; i++) {
    CFLPSolution* solution = constructive_phase(cflp_instance);
    solution = LocalSearch::apply(params_.grasp_local_search, solution, cflp_instance, params_);
    if (!best_solution || solution->is_better(best_solution)) {
      delete best_solution;
      best_solution = solution;
    } else {
      delete solution;
    }
  }
  return best_solution;
}

// Builds a randomized feasible solution using an RCL for facility opening.
CFLPSolution* GRASP_CFLP::constructive_phase(const CFLPInstance* inst) const {
  const int num_facilities = inst->get_num_facilities();
  const int num_clients = inst->get_num_clients();
  const std::vector<short>& capacities = inst->get_facilities_capacities();
  const std::vector<short>& facilities_costs = inst->get_facilities_costs();
  const std::vector<short>& demand = inst->get_clients_demand();
  const std::vector<short>& supply_costs = inst->get_supply_costs();
  const std::vector<std::vector<short>>& incompatibilities = inst->get_incompatibilities();

  // Sort facilities by ascending fixed cost per unit capacity
  std::vector<short> sorted_facilities(num_facilities);
  for (short i = 0; i < num_facilities; i++) sorted_facilities[i] = i;
  std::sort(sorted_facilities.begin(), sorted_facilities.end(), [&](short a, short b) {
    return facilities_costs[a] * capacities[b] < facilities_costs[b] * capacities[a];
  });

  // Calculate total demand
  long total_demand = 0;
  for (int i = 0; i < num_clients; i++) total_demand += demand[i];
  
  // Random number generator
  std::mt19937& gen = Random::generator();
  
  // Open facilities using RCL (Restricted Candidate List)
  std::vector<bool> open(num_facilities, false);
  std::vector<short> open_facilities;
  long accumulated = 0;
  const int slack = params_.slack;
  
  std::vector<bool> selected(num_facilities, false);
  int attempts = 0;
  int max_attempts = num_facilities * 2;
  
  // RCL: Select best candidates based on cost per unit capacity
  while (accumulated < total_demand && attempts < max_attempts) {
    // Build RCL with the best facilities not yet selected
    std::vector<short> candidates;
    for (int i = 0; i < num_facilities && (int)candidates.size() < params_.rcl_size; i++) {
      short facility = sorted_facilities[i];
      if (!selected[facility]) {
        candidates.push_back(facility);
      }
    }
    
    // If no candidates available, break
    if (candidates.empty()) break;
    
    // Randomly select one facility from the RCL
    std::uniform_int_distribution<int> dist(0, candidates.size() - 1);
    short facility = candidates[dist(gen)];
    
    if (!selected[facility]) {
      selected[facility] = true;
      open[facility] = true;
      open_facilities.push_back(facility);
      accumulated += capacities[facility];
    }
    attempts++;
  }
  
  // Add slack facilities randomly from remaining unopened facilities
  std::vector<short> remaining;
  for (int i = 0; i < num_facilities; i++) {
    if (!selected[sorted_facilities[i]]) {
      remaining.push_back(sorted_facilities[i]);
    }
  }
  
  std::shuffle(remaining.begin(), remaining.end(), gen);
  for (int i = 0; i < std::min(slack, (int)remaining.size()); i++) {
    short facility = remaining[i];
    open[facility] = true;
    open_facilities.push_back(facility);
    accumulated += capacities[facility];
  }

  // Initialize solution data structures
  int fixed_cost = 0;
  int transport_cost = 0;
  std::vector<short> residual_capacities(num_facilities, 0);
  std::vector<std::vector<std::pair<short, double>>> facilities_of(num_clients);
  std::vector<std::vector<std::pair<short, double>>> clients_of(num_facilities);
  std::vector<std::vector<short>> incomp_count(num_clients, std::vector<short>(num_facilities, 0));

  for (const short facility : open_facilities) {
    residual_capacities[facility] = capacities[facility];
    fixed_cost += facilities_costs[facility];
  }

  // Assign clients with randomized order to avoid bias
  std::vector<int> client_order(num_clients);
  for (int i = 0; i < num_clients; i++) client_order[i] = i;
  std::shuffle(client_order.begin(), client_order.end(), gen);
  
  for (int client_idx : client_order) {
    short demand_left = demand[client_idx];
    
    // Sort open facilities by supply cost (still deterministic for efficiency)
    std::vector<short> sorted_open = open_facilities;
    std::sort(sorted_open.begin(), sorted_open.end(), [&](short a, short b) {
      return supply_costs[client_idx * num_facilities + a] < 
             supply_costs[client_idx * num_facilities + b];
    });
    
    // Add small random perturbation to break ties randomly
    std::vector<std::pair<short, double>> cost_facilities;
    for (short j : sorted_open) {
      double perturbed_cost = supply_costs[client_idx * num_facilities + j];
      perturbed_cost += (std::uniform_real_distribution<double>(0, 0.001)(gen));
      cost_facilities.push_back({j, perturbed_cost});
    }
    
    std::sort(cost_facilities.begin(), cost_facilities.end(),
              [](const auto& a, const auto& b) { return a.second < b.second; });
    
    for (const auto& [j, _] : cost_facilities) {
      if (demand_left <= 0) break;
      if (residual_capacities[j] <= 0) continue;
      if (incomp_count[client_idx][j] > 0) continue;
      
      short q = std::min(demand_left, residual_capacities[j]);
      double fraction = (double)q / demand[client_idx];
      
      facilities_of[client_idx].push_back({j, fraction});
      clients_of[j].push_back({client_idx, fraction});
      residual_capacities[j] -= q;
      demand_left -= q;
      
      transport_cost += supply_costs[client_idx * num_facilities + j] * q;
      
      for (short incompat : incompatibilities[client_idx]) {
        incomp_count[incompat][j]++;
      }
    }
  }
  
  return new CFLPSolution(
    fixed_cost,
    transport_cost,
    fixed_cost + transport_cost,
    open,
    residual_capacities,
    facilities_of,
    clients_of,
    incomp_count
  );
}
