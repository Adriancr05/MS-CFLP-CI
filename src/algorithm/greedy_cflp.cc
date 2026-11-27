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

#include "../../include/algorithm/greedy_cflp.h"

// Constructor
GreedyCFLP::GreedyCFLP(const alg_params& params) : slack_(params.slack) {}

// Builds a feasible solution by opening cheapest facilities and assigning clients greedily by supply cost.
Solution* GreedyCFLP::solve(const Instance* instance) const {
  const auto* inst = dynamic_cast<const CFLPInstance*>(instance);
  const int num_facilities = inst->get_num_facilities();
  const int num_clients = inst->get_num_clients();
  const std::vector<short>& capacities = inst->get_facilities_capacities();
  const std::vector<short>& facilities_costs = inst->get_facilities_costs();
  const std::vector<short>& demand = inst->get_clients_demand();
  const std::vector<short>& supply_costs = inst->get_supply_costs();
  const std::vector<std::vector<short>>& incompatibilities = inst->get_incompatibilities();

  // Sort facilities by ascending fixed cost to open the cheapest ones first.
  std::vector<short> sorted_facilities(num_facilities);
  for (short i = 0; i < num_facilities; i++) sorted_facilities[i] = i;
  std::sort(sorted_facilities.begin(), sorted_facilities.end(), [&](short a, short b) {
    return facilities_costs[a] < facilities_costs[b];
  });

  // Open facilities in cost order until total capacity covers total demand, then add slack extras.
  long total_demand = 0;
  for (int i = 0; i < num_clients; i++) total_demand += demand[i];
  std::vector<bool> open(num_facilities, false);
  std::vector<short> open_facilities;
  long accumulated = 0;
  int slack = slack_;
  for (int i = 0; i < num_facilities; i++) {
    int j = sorted_facilities[i];
    if (accumulated < total_demand) {
      open[j] = true;
      open_facilities.push_back(j);
      accumulated += capacities[j];
    } else if (slack > 0) {
      // Open extra facilities to provide slack capacity for incompatibility handling.
      open[j] = true;
      open_facilities.push_back(j);
      slack--;
    } else {
      break;
    }
  }

  // Initialize solution data structures and accumulate fixed costs for open facilities.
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

  // Assign each client's demand to open facilities in order of cheapest supply cost.
  for (int i = 0; i < num_clients; i++) {
    short demand_left = demand[i];

    // Sort open facilities by ascending supply cost for this client.
    std::vector<short> sorted_open = open_facilities;
    std::sort(sorted_open.begin(), sorted_open.end(), [&](short a, short b) {
      return supply_costs[i * num_facilities + a] < supply_costs[i * num_facilities + b];
    });

    for (short j : sorted_open) {
      if (demand_left <= 0) break;
      if (residual_capacities[j] <= 0) continue;
      // Skip facility if any client incompatible with i is already assigned there.
      if (incomp_count[i][j] > 0) continue;

      // Assign as much demand as possible to j, limited by remaining demand and residual capacity.
      short q = std::min(demand_left, residual_capacities[j]);
      double fraction = (double)q / demand[i];

      facilities_of[i].push_back({ j, fraction });
      clients_of[j].push_back({ i, fraction });
      residual_capacities[j] -= q;
      demand_left -= q;

      transport_cost += supply_costs[i * num_facilities + j] * q;

      // Update incompatibility counters so clients incompatible with i cannot use facility j.
      for (short incompat : incompatibilities[i]) {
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
