#ifndef ALNS_FACTORIAL_HPP
#define ALNS_FACTORIAL_HPP

#include "solve_alns.hpp"

void factorialTestMT_ALNS(
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
);

#endif