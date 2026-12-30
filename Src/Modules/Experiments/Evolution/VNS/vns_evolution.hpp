#ifndef VNS_EVOLUTION_HPP
#define VNS_EVOLUTION_HPP

#include "solve_vns.hpp"

void evolutionMT_VNS(
    const VNSParams &parameters, 
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
);

#endif