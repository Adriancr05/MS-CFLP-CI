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

#include "../../include/solution/cflp_solution.h"

// Initializes all solution fields from the provided cost, assignment, and compatibility data.
CFLPSolution::CFLPSolution(
  const int fixed_cost,
  const int transport_cost,
  const int total_cost,
  const std::vector<bool>& open,
  const std::vector<short>& residual_capacities,
  const std::vector<std::vector<std::pair<short, double>>>& facilities_of,
  const std::vector<std::vector<std::pair<short, double>>>& clients_of,
  const std::vector<std::vector<short>>& incomp_count)
  : fixed_cost_(fixed_cost),
    transport_cost_(transport_cost),
    total_cost_(total_cost),
    open_(open),
    residual_capacities_(residual_capacities),
    facilities_of_(facilities_of),
    clients_of_(clients_of),
    incomp_count_(incomp_count) {}

// Counts the incompatible pairs of clients that share at least one facility.
int CFLPSolution::count_violated_incompatibilities(const CFLPInstance* instance) const {
  const std::vector<std::vector<short>>& incompatibilities = instance->get_incompatibilities();
  std::vector<bool> in_facility(instance->get_num_facilities(), false);
  int violated = 0;
  for (int i1 = 0; i1 < instance->get_num_clients(); i1++) {
    for (const auto& [j, fraction] : facilities_of_[i1]) in_facility[j] = true;
    for (short i2 : incompatibilities[i1]) {
      if (i2 <= i1) continue;
      for (const auto& [j, fraction] : facilities_of_[i2]) {
        if (in_facility[j]) { violated++; break; }
      }
    }
    for (const auto& [j, fraction] : facilities_of_[i1]) in_facility[j] = false;
  }
  return violated;
}

// Prints the solution to the output stream.
void CFLPSolution::print(const CFLPInstance* instance, long long time, std::ostream& os) const {
  int open_count = 0;
  for (bool b : open_) if (b) open_count++;
  os << "Open facilities   : " << open_count << std::endl;
  os << "Fixed Cost        : " << fixed_cost_ << std::endl;
  os << "Transport Cost    : " << transport_cost_ << std::endl;
  os << "Total Cost        : " << total_cost_ << std::endl;
  os << "Incompatibilities : " << count_violated_incompatibilities(instance) << " violated" << std::endl;
  os << "Time (s)          : " << time / 1000000.0 << std::endl;
}

// Prints the open facilities and the assignment of every customer. Facilities and customers are
// numbered from 1, as in the .dzn instance files.
void CFLPSolution::print_assignment(const CFLPInstance* instance, std::ostream& os) const {
  const int num_facilities = instance->get_num_facilities();
  const int num_clients = instance->get_num_clients();
  const std::vector<short>& capacities = instance->get_facilities_capacities();
  const std::vector<short>& facilities_costs = instance->get_facilities_costs();
  const std::vector<short>& demand = instance->get_clients_demand();
  const std::vector<short>& supply_costs = instance->get_supply_costs();

  // Units sent from each facility to each of its customers, sorted by facility.
  std::vector<std::vector<std::pair<int, long>>> units_of(num_clients);
  std::vector<long> load(num_facilities, 0);
  std::vector<int> customers(num_facilities, 0);
  for (int i = 0; i < num_clients; i++) {
    for (const auto& [j, fraction] : facilities_of_[i]) {
      const long units = std::lround(fraction * demand[i]);
      if (units <= 0) continue;
      units_of[i].push_back({ j, units });
      load[j] += units;
      customers[j]++;
    }
    std::sort(units_of[i].begin(), units_of[i].end());
  }

  os << "OPEN FACILITIES" << std::endl;
  os << "# facility  fixed_cost  load/capacity  customers" << std::endl;
  for (int j = 0; j < num_facilities; j++) {
    if (!open_[j]) continue;
    os << std::setw(10) << j + 1 << std::setw(12) << facilities_costs[j]
       << std::setw(9) << load[j] << "/" << std::left << std::setw(5) << capacities[j] << std::right
       << std::setw(11) << customers[j] << std::endl;
  }

  os << std::endl << "ASSIGNMENT" << std::endl;
  os << "# customer  demand  transport_cost  facility(units) ..." << std::endl;
  for (int i = 0; i < num_clients; i++) {
    long cost = 0;
    for (const auto& [j, units] : units_of[i]) cost += static_cast<long>(supply_costs[i * num_facilities + j]) * units;
    os << std::setw(10) << i + 1 << std::setw(8) << demand[i] << std::setw(16) << cost << " ";
    for (const auto& [j, units] : units_of[i]) os << " " << j + 1 << "(" << units << ")";
    os << std::endl;
  }
}

// Returns true if this solution has a strictly lower total cost than the given solution.
bool CFLPSolution::is_better(const Solution* solution) const {
  const auto* other = dynamic_cast<const CFLPSolution*>(solution);
  return total_cost_ < other->total_cost_;
}

// Checks whether or not the solution is feasible and its stored costs are correct.
bool CFLPSolution::check_solution(const Instance* instance) const {
  const auto inst = dynamic_cast<const CFLPInstance*>(instance);
  if (!inst) return false;
  const int num_facilities = inst->get_num_facilities();
  const int num_clients = inst->get_num_clients();
  const std::vector<short>& capacities = inst->get_facilities_capacities();
  const std::vector<short>& demand = inst->get_clients_demand();
  const std::vector<std::vector<short>>& incompatibilities = inst->get_incompatibilities();
  
  for (int i = 0; i < num_clients; i++) {
    short total_assigned = 0;
    for (const auto& [j, fraction] : facilities_of_[i]) {
      if (!open_[j]) {
        std::cerr << "ERROR: Client " << i << " is assigned to closed facility " << j << std::endl;
        return false;
      }
      short assigned_units = static_cast<short>(std::round(fraction * demand[i]));
      total_assigned += assigned_units;
    }
    if (total_assigned != demand[i]) {
      std::cerr << "ERROR: Client " << i << " demand not fully satisfied. Assigned: " 
                << total_assigned << " / " << demand[i] << std::endl;
      return false;
    }
  }
  
  std::vector<short> total_load(num_facilities, 0);
  for (int i = 0; i < num_clients; i++) {
    for (const auto& [j, fraction] : facilities_of_[i]) {
      short load = static_cast<short>(std::round(fraction * demand[i]));
      total_load[j] += load;
    }
  }
  
  for (int j = 0; j < num_facilities; j++) {
    if (total_load[j] > capacities[j]) {
      std::cerr << "ERROR: Facility " << j << " capacity exceeded. Load: " 
                << total_load[j] << " / " << capacities[j] << std::endl;
      return false;
    }
  }
  
  std::vector<std::vector<bool>> clients_in_facility(
    num_clients,
    std::vector<bool>(num_facilities, false)
  );
  
  for (int i = 0; i < num_clients; i++) {
    for (const auto& [j, fraction] : facilities_of_[i]) {
      if (fraction > 1e-9) {
        clients_in_facility[i][j] = true;
      }
    }
  }
  
  for (int i1 = 0; i1 < num_clients; i1++) {
    for (short i2 : incompatibilities[i1]) {
      if (i2 <= i1) continue;
      
      for (int j = 0; j < num_facilities; j++) {
        if (clients_in_facility[i1][j] && clients_in_facility[i2][j]) {
          std::cerr << "ERROR: Incompatible clients " << i1 << " and " << i2 
                    << " are both assigned to facility " << j << std::endl;
          return false;
        }
      }
    }
  }
  
  // Recompute the objective function from scratch with integer units.
  const std::vector<short>& facilities_costs = inst->get_facilities_costs();
  const std::vector<short>& supply_costs = inst->get_supply_costs();
  long long fixed = 0;
  long long transport = 0;
  for (int j = 0; j < num_facilities; j++) if (open_[j]) fixed += facilities_costs[j];
  for (int i = 0; i < num_clients; i++) {
    for (const auto& [j, fraction] : facilities_of_[i]) {
      transport += static_cast<long long>(supply_costs[i * num_facilities + j]) * std::lround(fraction * demand[i]);
    }
  }
  if (fixed != fixed_cost_ || transport != transport_cost_ || fixed + transport != total_cost_) {
    std::cerr << "ERROR: Stored costs (" << fixed_cost_ << " + " << transport_cost_ << " = " << total_cost_
              << ") do not match the real ones (" << fixed << " + " << transport << " = "
              << fixed + transport << ")" << std::endl;
    return false;
  }

  return true;
}

// Recomputes fixed and transport costs from the current assignment, using integer units of demand.
void CFLPSolution::recalculate_costs(
  const std::vector<short>& facilities_costs,
  const std::vector<short>& supply_costs,
  const std::vector<short>& demand,
  int num_facilities
) {
  fixed_cost_ = 0;
  for (int j = 0; j < (int)open_.size(); j++) {
    if (open_[j]) fixed_cost_ += facilities_costs[j];
  }
  transport_cost_ = 0;
  int num_clients = (int)facilities_of_.size();
  for (int i = 0; i < num_clients; i++) {
    for (const auto& [j, fraction] : facilities_of_[i]) {
      transport_cost_ += supply_costs[i * num_facilities + j] * static_cast<int>(std::lround(fraction * demand[i]));
    }
  }
  total_cost_ = fixed_cost_ + transport_cost_;
}
