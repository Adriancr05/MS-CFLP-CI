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

#include "../include/utils/tools.h"

int main(int argc, char* argv[]) {
  try { 
    args options = parse_args(argc, argv);
    if (options.show_help) { show_help(); return 0; }
    execute_ms_cflp_ci(options);
    return 0;
  } catch (const std::exception& exception) {
    std::cerr << exception.what() << std::endl;
    return 1;
  }
}
