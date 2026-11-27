/**
 * Universidad de La Laguna
 * Escuela Superior de Ingeniería y Tecnología
 * Grado en Ingeniería Informática
 * Diseño y Análisis de Algoritmos
 * Práctica 5 - MS-CFLP-CI
 *
 * @author Adrián Castro Rodríguez
 * @since Apr 21 2026
 */

#include "../../include/algorithm/local_search.h"

// Number of neighborhood operators used by the VND variants.
constexpr int num_operators = 4;

// Signature shared by every neighborhood operator.
using Operator = CFLPSolution* (*)(CFLPSolution*, const CFLPInstance*);

// Neighborhood operators, in the order used by the deterministic VND.
static const std::array<Operator, num_operators> operators = {
  LocalSearch::shift,
  LocalSearch::swap_clients,
  LocalSearch::swap_facilities,
  LocalSearch::incompatibility_elimination
};

// Runs the requested local search strategy over the given solution.
CFLPSolution* LocalSearch::apply(LocalSearchType type, CFLPSolution* solution, const CFLPInstance* instance,
  const alg_params& params) {
  switch (type) {
    case LocalSearchType::VND: return vnd(solution, instance);
    case LocalSearchType::RVND: return rvnd(solution, instance);
    default: return vnd_rl(solution, instance, params.alpha, params.epsilon, params.initial_q);
  }
}

// Variable Neighborhood Descent: restarts from the first operator after every improvement.
// Operators work in place, so an improvement is detected by comparing the cost before and after.
CFLPSolution* LocalSearch::vnd(CFLPSolution* solution, const CFLPInstance* instance) {
  int i = 0;
  while (i < num_operators) {
    const int cost_before = solution->get_total_cost();
    solution = operators[i](solution, instance);
    if (solution->get_total_cost() < cost_before) {
      i = 0;
    } else {
      i++;
    }
  }
  return solution;
}

// Random Variable Neighborhood Descent: like VND, but the operator order is shuffled after every improvement.
CFLPSolution* LocalSearch::rvnd(CFLPSolution* solution, const CFLPInstance* instance) {
  std::mt19937& rng = Random::generator();
  std::array<Operator, num_operators> order = operators;
  std::shuffle(order.begin(), order.end(), rng);
  int i = 0;
  while (i < num_operators) {
    const int cost_before = solution->get_total_cost();
    solution = order[i](solution, instance);
    if (solution->get_total_cost() < cost_before) {
      std::shuffle(order.begin(), order.end(), rng);
      i = 0;
    } else {
      i++;
    }
  }
  return solution;
}

// VND with Reinforcement Learning: the next operator is the one with the highest Q-value (or a random
// order with probability epsilon), and Q-values are updated with Q <- Q + alpha * (reward - Q).
CFLPSolution* LocalSearch::vnd_rl(CFLPSolution* solution, const CFLPInstance* instance,
  double alpha, double epsilon, double initial_q) {
  std::mt19937& rng = Random::generator();
  std::uniform_real_distribution<double> epsilon_dist(0.0, 1.0);

  std::vector<int> pending(num_operators);
  std::iota(pending.begin(), pending.end(), 0);
  std::array<double, num_operators> q_values;
  q_values.fill(initial_q);

  while (!pending.empty()) {
    if (epsilon_dist(rng) < epsilon) {
      std::shuffle(pending.begin(), pending.end(), rng);
    } else {
      std::stable_sort(pending.begin(), pending.end(),
        [&](int a, int b) { return q_values[a] > q_values[b]; });
    }

    int reward;
    const int op_idx = pending.front();
    const int cost_before = solution->get_total_cost();
    solution = operators[op_idx](solution, instance);

    if (solution->get_total_cost() < cost_before) {
      pending.resize(num_operators);
      std::iota(pending.begin(), pending.end(), 0);
      reward = 1;
    } else {
      pending.erase(pending.begin());
      reward = 0;
    }

    q_values[op_idx] = q_values[op_idx] + alpha * (reward - q_values[op_idx]);
  }

  return solution;
}

// Applies the first demand transfer of any client from one open facility to another that reduces cost.
CFLPSolution* LocalSearch::shift(CFLPSolution* solution, const CFLPInstance* instance) {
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

  // Scan the neighbourhood and capture the first improving move.
  int move_i  = -1;
  int move_j1 = -1;
  int move_j2 = -1;
  short move_q =  0;

  for (int i = 0; i < num_clients && move_i == -1; i++) {
    for (int fi = 0; fi < (int)facilities_of[i].size() && move_i == -1; fi++) {
      short j1 = facilities_of[i][fi].first;
      double frac1 = facilities_of[i][fi].second;
      short q_current = static_cast<short>(frac1 * demand[i] + 0.5);
      if (q_current == 0) continue;
      int cost_j1 = supply_costs[i * num_facilities + j1];

      for (int j2 = 0; j2 < num_facilities; j2++) {
        if (!open[j2] || j2 == j1) continue;
        if (incomp_count[i][j2] > 0) continue;
        if (residual_capacities[j2] <= 0) continue;

        short q = std::min(q_current, residual_capacities[j2]);
        if (q == 0) continue;

        int cost_j2 = supply_costs[i * num_facilities + j2];
        int delta = q * (cost_j2 - cost_j1);

        // First improvement: record move and stop scanning.
        if (delta < 0) {
          move_i  = i;
          move_j1 = j1;
          move_j2 = j2;
          move_q  = q;
          break;
        }
      }
    }
  }

  // No improving move found; return the original solution unchanged.
  if (move_i == -1) return solution;

  // Apply the shift now that we are outside all iterator loops.
  double delta_frac = (double)move_q / demand[move_i];

  // Update fraction for j1 in facilities_of[move_i].
  for (auto& [j, frac] : facilities_of[move_i]) {
    if (j == move_j1) { frac -= delta_frac; break; }
  }

  // Add or increase the fraction for j2 in facilities_of[move_i].
  bool j2_already_present = false;
  for (auto& [j, frac] : facilities_of[move_i]) {
    if (j == move_j2) { frac += delta_frac; j2_already_present = true; break; }
  }
  if (!j2_already_present) facilities_of[move_i].push_back({ (short)move_j2, delta_frac });

  // Remove entries with negligible fraction to keep the list clean.
  facilities_of[move_i].erase(
    std::remove_if(facilities_of[move_i].begin(), facilities_of[move_i].end(),
      [](const std::pair<short, double>& p){ return p.second < 1e-9; }),
    facilities_of[move_i].end()
  );

  // Mirror the change in clients_of[j1].
  for (auto& [c, frac] : clients_of[move_j1]) {
    if (c == move_i) { frac -= delta_frac; break; }
  }
  clients_of[move_j1].erase(
    std::remove_if(clients_of[move_j1].begin(), clients_of[move_j1].end(),
      [](const std::pair<short, double>& p){ return p.second < 1e-9; }),
    clients_of[move_j1].end()
  );

  // Add or increase the client entry in clients_of[j2].
  bool j2_client_present = false;
  for (auto& [c, frac] : clients_of[move_j2]) {
    if (c == move_i) { frac += delta_frac; j2_client_present = true; break; }
  }
  if (!j2_client_present) clients_of[move_j2].push_back({ (short)move_i, delta_frac });

  // Update residual capacities.
  residual_capacities[move_j1] += move_q;
  residual_capacities[move_j2] -= move_q;

  // If client i no longer uses j1, decrement incompatibility counters for j1.
  bool still_in_j1 = false;
  for (const auto& [j, frac] : facilities_of[move_i]) {
    if (j == move_j1) { still_in_j1 = (frac > 1e-9); break; }
  }
  if (!still_in_j1) {
    for (short incompat : incompatibilities[move_i]) {
      if (incomp_count[incompat][move_j1] > 0) incomp_count[incompat][move_j1]--;
    }
  }

  // If client i was not previously using j2, increment incompatibility counters for j2.
  if (!j2_already_present) {
    for (short incompat : incompatibilities[move_i]) {
      incomp_count[incompat][move_j2]++;
    }
  }

  solution->recalculate_costs(facilities_costs, supply_costs, demand, num_facilities);
  return solution;
}

// Applies the first improving exchange of assignments between two clients across two different facilities.
CFLPSolution* LocalSearch::swap_clients(CFLPSolution* solution, const CFLPInstance* instance) {
  const int num_facilities = instance->get_num_facilities();
  const int num_clients = instance->get_num_clients();
  const std::vector<short>& supply_costs = instance->get_supply_costs();
  const std::vector<short>& facilities_costs = instance->get_facilities_costs();
  const std::vector<short>& demand = instance->get_clients_demand();
  const std::vector<std::vector<short>>& incompatibilities = instance->get_incompatibilities();

  std::vector<std::vector<std::pair<short, double>>>& facilities_of = solution->get_facilities_of();
  std::vector<std::vector<std::pair<short, double>>>& clients_of = solution->get_clients_of();
  std::vector<short>& residual_capacities = solution->get_residual_capacities();
  std::vector<std::vector<short>>& incomp_count = solution->get_incomp_count();

  // Scan the neighbourhood and capture the first improving move.
  int move_i1 = -1, move_i2 = -1;
  short move_j1 = -1, move_j2 = -1;
  double move_frac1 = 0.0, move_frac2 = 0.0;

  for (int i1 = 0; i1 < num_clients && move_i1 == -1; i1++) {
    const std::vector<short>& incompat_i1 = incompatibilities[i1];
    for (int fi1 = 0; fi1 < (int)facilities_of[i1].size() && move_i1 == -1; fi1++) {
      short  j1 = facilities_of[i1][fi1].first;
      double frac1 = facilities_of[i1][fi1].second;
      short q1 = static_cast<short>(frac1 * demand[i1] + 0.5);
      if (q1 == 0) continue;
      int c_i1_j1 = supply_costs[i1 * num_facilities + j1];

      for (int i2 = i1 + 1; i2 < num_clients && move_i1 == -1; i2++) {
        // Skip pairs that are mutually incompatible, as they can never share a facility.
        bool mutually_incompat = false;
        for (short x : incompat_i1) { if (x == i2) { mutually_incompat = true; break; } }
        if (mutually_incompat) continue;

        for (int fi2 = 0; fi2 < (int)facilities_of[i2].size() && move_i1 == -1; fi2++) {
          short  j2 = facilities_of[i2][fi2].first;
          double frac2 = facilities_of[i2][fi2].second;
          if (j2 == j1) continue;
          short q2 = static_cast<short>(frac2 * demand[i2] + 0.5);
          if (q2 == 0) continue;
          int c_i2_j2 = supply_costs[i2 * num_facilities + j2];

          // Verify j1 has enough residual capacity to absorb i2's demand after releasing i1's share.
          short cap_j1_after = residual_capacities[j1] + q1;
          if (cap_j1_after < q2) continue;

          // Verify j2 has enough residual capacity to absorb i1's demand after releasing i2's share.
          short cap_j2_after = residual_capacities[j2] + q2;
          if (cap_j2_after < q1) continue;

          // Check if i2 can be placed in j1, accounting for i1 potentially leaving j1.
          bool i1_fully_leaves_j1 = (frac1 >= 1.0 - 1e-9) || (facilities_of[i1].size() == 1);
          int adj_incomp_i2_j1 = incomp_count[i2][j1];
          if (i1_fully_leaves_j1) {
            for (short x : incompatibilities[i2]) {
              if (x == i1) { adj_incomp_i2_j1 = std::max(0, adj_incomp_i2_j1 - 1); break; }
            }
          }
          if (adj_incomp_i2_j1 > 0) continue;

          // Check if i1 can be placed in j2, accounting for i2 potentially leaving j2.
          bool i2_fully_leaves_j2 = (frac2 >= 1.0 - 1e-9) || (facilities_of[i2].size() == 1);
          int adj_incomp_i1_j2 = incomp_count[i1][j2];
          if (i2_fully_leaves_j2) {
            for (short x : incompatibilities[i1]) {
              if (x == i2) { adj_incomp_i1_j2 = std::max(0, adj_incomp_i1_j2 - 1); break; }
            }
          }
          if (adj_incomp_i1_j2 > 0) continue;

          // Compute the net cost change of swapping i1 to j2 and i2 to j1.
          int c_i1_j2 = supply_costs[i1 * num_facilities + j2];
          int c_i2_j1 = supply_costs[i2 * num_facilities + j1];
          int delta = (c_i1_j2 - c_i1_j1) * q1 + (c_i2_j1 - c_i2_j2) * q2;

          // First improvement: record move and stop scanning.
          if (delta < 0) {
            move_i1 = i1; move_i2 = i2;
            move_j1 = j1; move_j2 = j2;
            move_frac1 = frac1; move_frac2 = frac2;
          }
        }
      }
    }
  }

  // No improving swap found; return the original solution unchanged.
  if (move_i1 == -1) return solution;

  // Apply the swap now that we are outside all iterator loops.
  short q1 = static_cast<short>(move_frac1 * demand[move_i1] + 0.5);
  short q2 = static_cast<short>(move_frac2 * demand[move_i2] + 0.5);

  // Move i1: remove from j1, merge into j2.
  facilities_of[move_i1].erase(
    std::remove_if(facilities_of[move_i1].begin(), facilities_of[move_i1].end(),
      [&](const std::pair<short,double>& p){ return p.first == move_j1; }),
    facilities_of[move_i1].end());
  bool i1_already_in_j2 = false;
  for (auto& [j, f] : facilities_of[move_i1]) {
    if (j == move_j2) { f += move_frac1; i1_already_in_j2 = true; break; }
  }
  if (!i1_already_in_j2) facilities_of[move_i1].push_back({ move_j2, move_frac1 });

  // Move i2: remove from j2, merge into j1.
  facilities_of[move_i2].erase(
    std::remove_if(facilities_of[move_i2].begin(), facilities_of[move_i2].end(),
      [&](const std::pair<short,double>& p){ return p.first == move_j2; }),
    facilities_of[move_i2].end());
  bool i2_already_in_j1 = false;
  for (auto& [j, f] : facilities_of[move_i2]) {
    if (j == move_j1) { f += move_frac2; i2_already_in_j1 = true; break; }
  }
  if (!i2_already_in_j1) facilities_of[move_i2].push_back({ move_j1, move_frac2 });

  // Mirror in clients_of[j1]: remove i1, merge i2.
  clients_of[move_j1].erase(
    std::remove_if(clients_of[move_j1].begin(), clients_of[move_j1].end(),
      [&](const std::pair<short,double>& p){ return p.first == move_i1; }),
    clients_of[move_j1].end());
  bool i2_in_j1_clients = false;
  for (auto& [c, f] : clients_of[move_j1]) {
    if (c == move_i2) { f += move_frac2; i2_in_j1_clients = true; break; }
  }
  if (!i2_in_j1_clients) clients_of[move_j1].push_back({ (short)move_i2, move_frac2 });

  // Mirror in clients_of[j2]: remove i2, merge i1.
  clients_of[move_j2].erase(
    std::remove_if(clients_of[move_j2].begin(), clients_of[move_j2].end(),
      [&](const std::pair<short,double>& p){ return p.first == move_i2; }),
    clients_of[move_j2].end());
  bool i1_in_j2_clients = false;
  for (auto& [c, f] : clients_of[move_j2]) {
    if (c == move_i1) { f += move_frac1; i1_in_j2_clients = true; break; }
  }
  if (!i1_in_j2_clients) clients_of[move_j2].push_back({ (short)move_i1, move_frac1 });

  // Adjust residual capacities: net change per facility is the difference in demand served.
  residual_capacities[move_j1] += q1 - q2;
  residual_capacities[move_j2] += q2 - q1;

  // Undo incompatibility contributions of i1 and i2 in their old facilities.
  for (short incompat : incompatibilities[move_i1]) {
    if (incomp_count[incompat][move_j1] > 0) incomp_count[incompat][move_j1]--;
  }
  for (short incompat : incompatibilities[move_i2]) {
    if (incomp_count[incompat][move_j2] > 0) incomp_count[incompat][move_j2]--;
  }
  // Add incompatibility contributions of i1 and i2 in their new facilities (only if they were not there yet).
  if (!i1_already_in_j2) {
    for (short incompat : incompatibilities[move_i1]) {
      incomp_count[incompat][move_j2]++;
    }
  }
  if (!i2_already_in_j1) {
    for (short incompat : incompatibilities[move_i2]) {
      incomp_count[incompat][move_j1]++;
    }
  }

  solution->recalculate_costs(facilities_costs, supply_costs, demand, num_facilities);
  return solution;
}

// Applies the first improving swap between an open and a closed facility, rerouting all clients of the open one.
CFLPSolution* LocalSearch::swap_facilities(CFLPSolution* solution, const CFLPInstance* instance) {
  const int num_facilities = instance->get_num_facilities();
  const std::vector<short>& supply_costs = instance->get_supply_costs();
  const std::vector<short>& facilities_costs = instance->get_facilities_costs();
  const std::vector<short>& capacities = instance->get_facilities_capacities();
  const std::vector<short>& demand = instance->get_clients_demand();
  const std::vector<std::vector<short>>& incompatibilities = instance->get_incompatibilities();

  std::vector<std::vector<std::pair<short, double>>>& facilities_of = solution->get_facilities_of();
  std::vector<std::vector<std::pair<short, double>>>& clients_of = solution->get_clients_of();
  std::vector<short>& residual_capacities = solution->get_residual_capacities();
  std::vector<bool>& open = solution->get_open();
  std::vector<std::vector<short>>& incomp_count = solution->get_incomp_count();

  for (int jopen = 0; jopen < num_facilities; jopen++) {
    if (!open[jopen]) continue;
    // Saving from closing jopen: recover its fixed cost and all its transport costs.
    int saved_fixed = facilities_costs[jopen];

    // Compute the total demand currently served by jopen.
    short total_served = 0;
    for (const auto& [c, frac] : clients_of[jopen]) {
      total_served += static_cast<short>(frac * demand[c] + 0.5);
    }

    for (int jclosed = 0; jclosed < num_facilities; jclosed++) {
      if (open[jclosed]) continue;
      // Opening jclosed incurs its fixed cost.
      int added_fixed = facilities_costs[jclosed];

      // Skip if jclosed cannot absorb all demand currently served by jopen.
      if (capacities[jclosed] < total_served) continue;

      // Check that every client of jopen can be legally assigned to jclosed.
      bool feasible = true;
      for (const auto& [c, frac] : clients_of[jopen]) {
        // A client cannot move to jclosed if any of its incompatible peers are already there.
        // Incompatibility contributions from jopen clients themselves are excluded from the check.
        int effective_incomp = incomp_count[c][jclosed];
        // Subtract contributions that come from other clients of jopen (they will also leave).
        for (const auto& [c2, frac2] : clients_of[jopen]) {
          if (c2 == c) continue;
          for (short incompat : incompatibilities[c]) {
            if (incompat == c2) { effective_incomp--; break; }
          }
        }
        if (effective_incomp > 0) { feasible = false; break; }
      }
      if (!feasible) continue;

      // Compute the transport cost delta: difference between rerouting each client to jclosed vs jopen.
      int transport_delta = 0;
      for (const auto& [c, frac] : clients_of[jopen]) {
        short q = static_cast<short>(frac * demand[c] + 0.5);
        int old_cost = supply_costs[c * num_facilities + jopen];
        int new_cost = supply_costs[c * num_facilities + jclosed];
        transport_delta += q * (new_cost - old_cost);
      }

      // Net cost change: lose saved_fixed, pay added_fixed, and change transport costs.
      int delta = added_fixed - saved_fixed + transport_delta;

      // First improvement: apply immediately upon finding any cost reduction.
      if (delta >= 0) continue;

      // Apply the swap: open jclosed and close jopen, rerouting all clients of jopen to jclosed.
      open[jopen] = false;
      open[jclosed] = true;
      residual_capacities[jclosed] = capacities[jclosed];

      for (auto& [c, frac] : clients_of[jopen]) {
        short q = static_cast<short>(frac * demand[c] + 0.5);

        // Update facilities_of[c]: remove jopen entry, merge into jclosed.
        facilities_of[c].erase(
          std::remove_if(facilities_of[c].begin(), facilities_of[c].end(),
            [&](const std::pair<short,double>& p){ return p.first == jopen; }),
          facilities_of[c].end());
        bool c_already_in_jclosed = false;
        for (auto& [j, f] : facilities_of[c]) {
          if (j == jclosed) { f += frac; c_already_in_jclosed = true; break; }
        }
        if (!c_already_in_jclosed) facilities_of[c].push_back({ (short)jclosed, frac });

        // Register client c in clients_of[jclosed], merging if already present.
        bool c_in_jclosed_clients = false;
        for (auto& [cl, f] : clients_of[jclosed]) {
          if (cl == c) { f += frac; c_in_jclosed_clients = true; break; }
        }
        if (!c_in_jclosed_clients) clients_of[jclosed].push_back({ c, frac });
        residual_capacities[jclosed] -= q;

        // Undo incompatibility contributions of c in jopen.
        for (short incompat : incompatibilities[c]) {
          if (incomp_count[incompat][jopen] > 0) incomp_count[incompat][jopen]--;
        }
        // Add incompatibility contributions of c in jclosed only if c is new to jclosed.
        if (!c_already_in_jclosed) {
          for (short incompat : incompatibilities[c]) {
            incomp_count[incompat][jclosed]++;
          }
        }
      }

      // Clear client list of the now-closed facility and reset its residual capacity.
      clients_of[jopen].clear();
      residual_capacities[jopen] = 0;

      solution->recalculate_costs(facilities_costs, supply_costs, demand, num_facilities);
      return solution;
    }
  }
  // No improving facility swap found; return the original solution unchanged.
  return solution;
}

// Finds the client that causes the most incompatibility blocks and moves it to the first feasible
// facility that reduces cost.
CFLPSolution* LocalSearch::incompatibility_elimination(CFLPSolution* solution, const CFLPInstance* instance) {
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

  // Select the worst offender (most blocks) as the candidate to move.
  int max_blocks = 0;
  int worst_i = -1, worst_j = -1;
  double worst_frac = 0.0;

  for (int i = 0; i < num_clients; i++) {
    for (const auto& [j, frac] : facilities_of[i]) {
      // Count clients that cannot be assigned to j because of client i.
      int blocks = 0;
      for (short incompat : incompatibilities[i]) {
        // The incompatible client is blocked from j if it is not already there.
        bool already_in_j = false;
        for (const auto& [j2, f2] : facilities_of[incompat]) {
          if (j2 == j) { already_in_j = true; break; }
        }
        if (!already_in_j) blocks++;
      }
      if (blocks > max_blocks) {
        max_blocks = blocks;
        worst_i = i;
        worst_j = j;
        worst_frac = frac;
      }
    }
  }
  // No client is causing any incompatibility blocks; nothing to improve.
  if (worst_i == -1 || max_blocks == 0) return solution;

  short q_move = static_cast<short>(worst_frac * demand[worst_i] + 0.5);

  // Find the first open facility that can legally accept worst_i and reduces cost.
  for (int j2 = 0; j2 < num_facilities; j2++) {
    if (!open[j2] || j2 == worst_j) continue;
    // Skip if j2 has insufficient residual capacity for the demand to be moved.
    if (residual_capacities[j2] < q_move) continue;
    // Skip if any incompatible client of worst_i is already in j2.
    if (incomp_count[worst_i][j2] > 0) continue;

    // Compute the transport cost change of moving q_move units of worst_i from worst_j to j2.
    int old_cost = supply_costs[worst_i * num_facilities + worst_j];
    int new_cost = supply_costs[worst_i * num_facilities + j2];
    int delta = q_move * (new_cost - old_cost);

    // First improvement: apply immediately upon finding any cost reduction.
    if (delta >= 0) continue;

    // Apply the move: transfer worst_i's full assignment from worst_j to j2.
    double delta_frac = worst_frac;

    // Remove worst_i's entry in facilities_of and clients_of for worst_j.
    facilities_of[worst_i].erase(
      std::remove_if(facilities_of[worst_i].begin(), facilities_of[worst_i].end(),
        [&](const std::pair<short, double>& p) { return p.first == worst_j; }),
      facilities_of[worst_i].end()
    );

    clients_of[worst_j].erase(
      std::remove_if(clients_of[worst_j].begin(), clients_of[worst_j].end(),
        [&](const std::pair<short, double>& p) { return p.first == worst_i; }),
      clients_of[worst_j].end()
    );

    // Add or merge worst_i's entry in facilities_of for j2.
    bool fac_j2_present = false;
    for (auto& [j, f] : facilities_of[worst_i]) {
      if (j == j2) { f += delta_frac; fac_j2_present = true; break; }
    }
    if (!fac_j2_present) facilities_of[worst_i].push_back({ (short)j2, delta_frac });

    // Add or merge worst_i's entry in clients_of for j2.
    bool cli_j2_present = false;
    for (auto& [c, f] : clients_of[j2]) {
      if (c == worst_i) { f += delta_frac; cli_j2_present = true; break; }
    }
    if (!cli_j2_present) clients_of[j2].push_back({ (short)worst_i, delta_frac });

    // Update residual capacities.
    residual_capacities[worst_j] += q_move;
    residual_capacities[j2]      -= q_move;

    // Decrement incompatibility counters for worst_j since worst_i has left.
    for (short incompat : incompatibilities[worst_i]) {
      if (incomp_count[incompat][worst_j] > 0) incomp_count[incompat][worst_j]--;
    }
    // Increment incompatibility counters for j2 since worst_i has arrived (only if it was not there yet).
    if (!fac_j2_present) {
      for (short incompat : incompatibilities[worst_i]) {
        incomp_count[incompat][j2]++;
      }
    }

    solution->recalculate_costs(facilities_costs, supply_costs, demand, num_facilities);
    return solution;
  }
  // No feasible destination found that improves the solution.
  return solution;
}
