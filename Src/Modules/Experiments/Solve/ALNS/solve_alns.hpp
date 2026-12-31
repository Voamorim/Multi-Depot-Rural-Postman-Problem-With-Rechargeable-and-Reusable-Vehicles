#ifndef SOLVE_ALNS_HPP
#define SOLVE_ALNS_HPP

#include "solve_mt.hpp"
#include "alns.hpp"

tuple<FO, Solution2D> solveMT_ALNS(
    const ALNSParams& parameters,
    Graph &graph, 
    const Instance &instance, 
    CsvBuilder* evolution_csv,
    mt19937& gen, 
    const bool verbose
);

#endif