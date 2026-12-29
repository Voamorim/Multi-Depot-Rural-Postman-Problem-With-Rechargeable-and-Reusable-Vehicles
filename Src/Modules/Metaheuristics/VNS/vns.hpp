#ifndef VNS_HPP
#define VNS_HPP

#include "instance.hpp"
#include "md_rpp_rrv.hpp"
#include "graph.hpp"
#include "intra_route_neighborhood_operators.hpp"
#include "inter_route_neighborhood_operators.hpp"
#include "timer.hpp"
#include "evaluate.hpp"
#include "mt.hpp"
#include "build_csv.hpp"
#include "paths.hpp"
#include "args.hpp"

#include <vector>
#include <algorithm>
#include <random>
#include <map>
#include <tuple>
#include <chrono>
#include <fstream>

struct VNSParams {
    int VNSMax = 100;   // Maximo de iteracoes sem melhora
    int VMax = 5;       // Numero maximo de vizinhancas
    int VNDMax = 20;    // Maximo de iteracoes do VND (Busca Local)
};

tuple<FO, Solution2D> solveMT_VNS(
    const VNSParams &parameters, 
    Graph& graph, 
    const Instance &instance, 
    CsvBuilder* evolution_csv,
    mt19937& gen,
    const bool verbose
);

void evolutionMT_VNS(
    const VNSParams &parameters, 
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
);

void factorialTestMT_VNS(
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
);

Solution2D vns(
    const Solution2D &initial_sol,
    const int VNSMax,
    const int VMax,
    const int VNDMax,
    Graph& graph,
    const Instance& instance,
    CsvBuilder* evolution_csv,
    mt19937& gen,
    Timer& timer,
    const bool verbose
);

#endif