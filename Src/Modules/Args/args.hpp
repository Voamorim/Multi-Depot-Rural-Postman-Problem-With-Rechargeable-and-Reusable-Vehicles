#ifndef ARGS_HPP
#define ARGS_HPP

#include "paths.hpp"

#include <string>
#include <iostream>
#include <cstring>
#include <filesystem>
#include <tuple>

using namespace std;

enum SolutionMethod {
    MT_HEURISTIC = 1,
    VNS_METAHEURISTIC = 2,
    ALNS_METAHEURISTIC = 3,
    ALL = 4
};

enum RunMode {
    DEFAULT_MODE = 1,
    FACTORIAL_MODE = 2,
    EVOLUTION_MODE = 3,
    BENCHMARK_MODE = 4
};

struct RunConfig {
    char instance_set = 'A';
    int instance_id = 1;
    std::filesystem::path instance_path;
    int method = VNS_METAHEURISTIC;
    int mode = DEFAULT_MODE;
    bool verbose = false;
};

namespace Args {
    // Conjunto de instancias (A, B ou C)
    const string INSTANCE_SET_SHORT_FLAG    = "-s";
    const string INSTANCE_SET_LONG_FLAG     = "--set";

    // ID da instancia
    const string INSTANCE_ID_SHORT_FLAG     = "-i";
    const string INSTANCE_ID_LONG_FLAG      = "--id";

    // Metodo de solucao (MT, VNS, ALNS ou ALL)
    const string METHOD_SHORT_FLAG          = "-m";
    const string METHOD_LONG_FLAG           = "--method";

    // Modo da solucao (Default, Fatorial ou Evolucao)
    const string MODE_SHORT_FLAG            = "-o";
    const string MODE_LONG_FLAG             = "--mode";
   
    // Verboso 
    const string VERBOSE_SHORT_FLAG         = "-v";
    const string VERBOSE_LONG_FLAG          = "--verbose";

    // Ajuda
    const string HELP_SHORT_FLAG            = "-h";
    const string HELP_LONG_FLAG             = "--help";

    RunConfig parseArgs(const int argc, char** argv);
    void printHelp();
}

#endif