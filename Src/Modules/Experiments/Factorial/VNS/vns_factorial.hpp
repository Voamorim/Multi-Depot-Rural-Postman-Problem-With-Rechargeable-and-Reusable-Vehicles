#ifndef VNS_FACTORIAL_HPP
#define VNS_FACTORIAL_HPP

#include "solve_vns.hpp"

void factorialTestMT_VNS(
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
);

#endif