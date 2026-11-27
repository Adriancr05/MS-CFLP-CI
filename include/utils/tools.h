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

#ifndef TOOLS_H
#define TOOLS_H

#include <cmath>
#include <cctype>
#include <string>
#include <vector>
#include <limits>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iostream>
#include <stdexcept>

#include "random.h"
#include "chronometer.h"
#include "../algorithm/alg_params.h"
#include "../algorithm/gvns_cflp.h"
#include "../algorithm/grasp_cflp.h"
#include "../algorithm/greedy_cflp.h"

// Algorithms available to solve an instance.
enum class AlgorithmType { GREEDY, GRASP, GVNS };

// Folder where the output files are written (created if it does not exist).
inline const std::string output_folder = "output";

// Stores command-line arguments: instance file, output file name, selected algorithm and its parameters.
struct args {
  bool show_help = false;
  AlgorithmType algorithm = AlgorithmType::GVNS;
  std::string filename = "";
  std::string output_name = "";  // Empty: the instance name with the .out extension.
  alg_params params;
};

void show_help();
std::filesystem::path output_path(const args&);
void execute_ms_cflp_ci(const args&);
args parse_args(int, char*[]);

#endif  // TOOLS_H
