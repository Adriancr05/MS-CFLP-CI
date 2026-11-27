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

#include "../../include/utils/tools.h"

// Displays the program usage instructions and available parameters.
void show_help() {
  const alg_params defaults;
  std::cout
    << "Usage: ./MS-CFLP-CI tests/wlpXX.dzn [options]" << std::endl
    << std::endl
    << "Options (every value has a default, so all of them are optional):" << std::endl
    << "   · --algorithm  | -alg  <greedy|grasp|gvns>   →   Algorithm used to solve the instance (default: gvns)" << std::endl
    << "                          --greedy | --grasp | --gvns are accepted as shortcuts" << std::endl
    << "   · --seed       | -s    <seed>                →   Random number generator seed (default: random)" << std::endl
    << "   · --slack      | -sl   <facilities>          →   Extra facilities opened by the constructive phase (default: "
    << defaults.slack << ")" << std::endl
    << "   · --iterations | -it   <iterations>          →   Iterations of the GRASP / GVNS main loop (default: "
    << defaults.iterations << ")" << std::endl
    << "   · --rcl        | -rcl  <size>                →   GRASP Restricted Candidate List size (default: "
    << defaults.rcl_size << ")" << std::endl
    << "   · --grasp-ls   | -gls  <vnd|rvnd|vnd-rl>     →   GRASP improvement phase (default: rvnd)" << std::endl
    << "   · --kmax       | -k    <k max>               →   GVNS maximum shaking intensity (default: "
    << defaults.k_max << ")" << std::endl
    << "   · --gvns-ls    | -vls  <vnd|rvnd|vnd-rl>     →   GVNS improvement phase (default: vnd-rl)" << std::endl
    << "   · --alpha      | -a    <alpha>               →   VND-RL learning rate, in [0, 1] (default: "
    << defaults.alpha << ")" << std::endl
    << "   · --epsilon    | -e    <epsilon>             →   VND-RL exploration probability, in [0, 1] (default: "
    << defaults.epsilon << ")" << std::endl
    << "   · --initial-q  | -q    <q>                   →   VND-RL initial Q-value of every operator (default: "
    << defaults.initial_q << ")" << std::endl
    << "   · --output     | -o    <file name>           →   Name of the output file, always written inside the" << std::endl
    << "                                                    " << output_folder << "/ folder (default: <instance name>.out)" << std::endl
    << "   · --help       | -h                          →   Shows this help" << std::endl;
}

// Parses a non-negative integer, rejecting signs, trailing garbage and values above max.
static unsigned long long parse_unsigned(const std::string& option, const std::string& value,
  unsigned long long max = std::numeric_limits<unsigned long long>::max()) {
  if (value.empty() || !std::isdigit(static_cast<unsigned char>(value[0]))) {
    throw std::invalid_argument("Invalid value for " + option + ": '" + value + "'");
  }
  size_t pos = 0;
  unsigned long long result = 0;
  try {
    result = std::stoull(value, &pos);
  } catch (const std::exception&) {
    throw std::invalid_argument("Invalid value for " + option + ": '" + value + "'");
  }
  if (pos != value.size() || result > max) {
    throw std::invalid_argument("Invalid value for " + option + ": '" + value + "'");
  }
  return result;
}

// Parses an integer in [min, max].
static int parse_int(const std::string& option, const std::string& value, int min) {
  const int result = static_cast<int>(parse_unsigned(option, value, std::numeric_limits<int>::max()));
  if (result < min) {
    throw std::invalid_argument("Value for " + option + " must be >= " + std::to_string(min));
  }
  return result;
}

// Parses a real number, rejecting trailing garbage.
static double parse_double(const std::string& option, const std::string& value) {
  size_t pos = 0;
  double result = 0.0;
  try {
    result = std::stod(value, &pos);
  } catch (const std::exception&) {
    throw std::invalid_argument("Invalid value for " + option + ": '" + value + "'");
  }
  if (pos != value.size() || !std::isfinite(result)) {
    throw std::invalid_argument("Invalid value for " + option + ": '" + value + "'");
  }
  return result;
}

// Parses a real number in [0, 1].
static double parse_probability(const std::string& option, const std::string& value) {
  const double result = parse_double(option, value);
  if (result < 0.0 || result > 1.0) {
    throw std::invalid_argument("Value for " + option + " must be in [0, 1]");
  }
  return result;
}

// Parses the name of a local search strategy.
static LocalSearchType parse_local_search(const std::string& option, const std::string& value) {
  if (value == "vnd") return LocalSearchType::VND;
  if (value == "rvnd") return LocalSearchType::RVND;
  if (value == "vnd-rl") return LocalSearchType::VND_RL;
  throw std::invalid_argument("Invalid value for " + option + ": '" + value + "' (use vnd, rvnd or vnd-rl)");
}

// Parses the name of an algorithm.
static AlgorithmType parse_algorithm(const std::string& option, const std::string& value) {
  if (value == "greedy") return AlgorithmType::GREEDY;
  if (value == "grasp") return AlgorithmType::GRASP;
  if (value == "gvns") return AlgorithmType::GVNS;
  throw std::invalid_argument("Invalid value for " + option + ": '" + value + "' (use greedy, grasp or gvns)");
}

// Parses command-line arguments and returns an args structure with the options.
args parse_args(int argc, char* argv[]) {
  args options;
  std::vector<std::string> args_list(argv, argv + argc);
  for (size_t i = 1; i < args_list.size(); i++) {
    if (args_list[i] == "--help" || args_list[i] == "-h") {
      options.show_help = true;
      return options;
    }
  }
  if (argc < 2) {
    throw std::invalid_argument("Missing instance file. Use --help for more information.");
  }
  options.filename = args_list[1];
  for (size_t i = 2; i < args_list.size(); i++) {
    const std::string& option = args_list[i];

    // Flags without a value.
    if (option == "--greedy") { options.algorithm = AlgorithmType::GREEDY; continue; }
    if (option == "--grasp") { options.algorithm = AlgorithmType::GRASP; continue; }
    if (option == "--gvns") { options.algorithm = AlgorithmType::GVNS; continue; }

    // Options followed by a value.
    static const std::vector<std::string> value_options = {
      "-alg", "--algorithm", "-s", "--seed", "-sl", "--slack", "-it", "--iterations", "-rcl", "--rcl",
      "-gls", "--grasp-ls", "-k", "--kmax", "-vls", "--gvns-ls", "-a", "--alpha", "-e", "--epsilon",
      "-q", "--initial-q", "-o", "--output"
    };
    if (std::find(value_options.begin(), value_options.end(), option) == value_options.end()) {
      throw std::invalid_argument("Unknown parameter: " + option + ". Use --help for more information.");
    }
    if (i + 1 >= args_list.size()) throw std::invalid_argument("Missing value for " + option);
    const std::string& value = args_list[++i];
    if (option == "-alg" || option == "--algorithm") {
      options.algorithm = parse_algorithm(option, value);
    } else if (option == "-s" || option == "--seed") {
      options.params.seed = static_cast<unsigned int>(
        parse_unsigned(option, value, std::numeric_limits<unsigned int>::max()));
    } else if (option == "-sl" || option == "--slack") {
      options.params.slack = parse_int(option, value, 0);
    } else if (option == "-it" || option == "--iterations") {
      options.params.iterations = parse_int(option, value, 1);
    } else if (option == "-rcl" || option == "--rcl") {
      options.params.rcl_size = parse_int(option, value, 1);
    } else if (option == "-gls" || option == "--grasp-ls") {
      options.params.grasp_local_search = parse_local_search(option, value);
    } else if (option == "-k" || option == "--kmax") {
      options.params.k_max = parse_int(option, value, 1);
    } else if (option == "-vls" || option == "--gvns-ls") {
      options.params.gvns_local_search = parse_local_search(option, value);
    } else if (option == "-a" || option == "--alpha") {
      options.params.alpha = parse_probability(option, value);
    } else if (option == "-e" || option == "--epsilon") {
      options.params.epsilon = parse_probability(option, value);
    } else if (option == "-q" || option == "--initial-q") {
      options.params.initial_q = parse_double(option, value);
    } else if (option == "-o" || option == "--output") {
      // Only the file name is kept, so the file always ends up inside the output folder.
      const std::string name = std::filesystem::path(value).filename().string();
      if (name.empty() || name == "." || name == "..") {
        throw std::invalid_argument("Invalid value for " + option + ": '" + value + "'");
      }
      options.output_name = name;
    } else {
      throw std::invalid_argument("Unknown parameter: " + option + ". Use --help for more information.");
    }
  }
  return options;
}

// Returns the path of the output file: output/<name>, where name is the one given with --output or,
// by default, the instance file name with its extension replaced by .out (tests/wlp01.dzn -> output/wlp01.out).
std::filesystem::path output_path(const args& options) {
  std::filesystem::path name = options.output_name;
  if (name.empty()) name = std::filesystem::path(options.filename).filename().replace_extension(".out");
  return std::filesystem::path(output_folder) / name;
}

// Returns the name of an algorithm.
static std::string algorithm_name(AlgorithmType algorithm) {
  switch (algorithm) {
    case AlgorithmType::GREEDY: return "Greedy";
    case AlgorithmType::GRASP: return "GRASP";
    default: return "GVNS";
  }
}

// Returns the name of a local search strategy.
static std::string local_search_name(LocalSearchType type) {
  switch (type) {
    case LocalSearchType::VND: return "vnd";
    case LocalSearchType::RVND: return "rvnd";
    default: return "vnd-rl";
  }
}

// Returns the parameters that affect the given algorithm, as "name=value" pairs.
static std::string parameters_description(const args& options) {
  const alg_params& p = options.params;
  std::ostringstream os;
  os << "slack=" << p.slack;
  if (options.algorithm == AlgorithmType::GREEDY) return os.str();
  os << " seed=" << p.seed << " iterations=" << p.iterations;
  LocalSearchType local_search;
  if (options.algorithm == AlgorithmType::GRASP) {
    local_search = p.grasp_local_search;
    os << " rcl=" << p.rcl_size << " local_search=" << local_search_name(local_search);
  } else {
    local_search = p.gvns_local_search;
    os << " rcl=" << p.rcl_size << " k_max=" << p.k_max << " local_search=" << local_search_name(local_search);
  }
  if (local_search == LocalSearchType::VND_RL) {
    os << " alpha=" << p.alpha << " epsilon=" << p.epsilon << " initial_q=" << p.initial_q;
  }
  return os.str();
}

// Writes the complete solution (summary, open facilities and assignment) to the output file.
static void write_output(const args& options, const CFLPInstance& instance, const CFLPSolution& solution,
  long long time, const std::filesystem::path& path) {
  std::filesystem::create_directories(path.parent_path());
  std::ofstream file(path);
  if (!file.is_open()) throw std::runtime_error("Error: cannot create the output file " + path.string());
  file << "# MS-CFLP-CI solution. Facilities and customers are numbered from 1, as in the .dzn files." << std::endl;
  file << "Instance          : " << options.filename << std::endl;
  file << "Algorithm         : " << algorithm_name(options.algorithm) << std::endl;
  file << "Parameters        : " << parameters_description(options) << std::endl;
  solution.print(&instance, time, file);
  file << std::endl;
  solution.print_assignment(&instance, file);
  if (!file) throw std::runtime_error("Error: cannot write the output file " + path.string());
}

// Executes the given algorithm to solve the given instance.
void execute_ms_cflp_ci(const args& options) {
  const CFLPInstance instance(options.filename);
  const std::filesystem::path path = output_path(options);
  Random::set_seed(options.params.seed);

  Algorithm* algorithm = nullptr;
  switch (options.algorithm) {
    case AlgorithmType::GREEDY: algorithm = new GreedyCFLP(options.params); break;
    case AlgorithmType::GRASP: algorithm = new GRASP_CFLP(options.params); break;
    default: algorithm = new GVNS_CFLP(options.params); break;
  }

  Chronometer chrono;
  chrono.start();
  Solution* raw_solution = algorithm->solve(&instance);
  chrono.stop();
  delete algorithm;

  const auto* solution = dynamic_cast<const CFLPSolution*>(raw_solution);
  if (!solution || !solution->check_solution(&instance)) {
    delete raw_solution;
    throw std::runtime_error("Error: the algorithm did not find a feasible solution");
  }
  try {
    write_output(options, instance, *solution, chrono.get_time(), path);
  } catch (...) {
    delete solution;
    throw;
  }
  solution->print(&instance, chrono.get_time());
  if (options.algorithm != AlgorithmType::GREEDY) {
    std::cout << "Seed              : " << options.params.seed << std::endl;
  }
  std::cout << "Output file       : " << path.string() << std::endl;
  delete solution;
}
