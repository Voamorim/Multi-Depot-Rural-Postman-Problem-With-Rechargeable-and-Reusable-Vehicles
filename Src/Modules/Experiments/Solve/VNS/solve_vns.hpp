#ifndef SOLVE_VNS_HPP
#define SOLVE_VNS_HPP

#include "solve_mt.hpp"
#include "vns.hpp"

tuple<FO, Solution2D> solveMT_VNS(
    const VNSParams &parameters, 
    Graph& graph, 
    const Instance &instance, 
    CsvBuilder* evolution_csv,
    mt19937& gen,
    const bool verbose
);

#endif