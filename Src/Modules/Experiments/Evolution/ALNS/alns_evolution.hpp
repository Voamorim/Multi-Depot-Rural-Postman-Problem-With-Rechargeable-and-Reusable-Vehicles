#ifndef ALNS_EVOLUTION_HPP
#define ALNS_EVOLUTION_HPP

#include "paths.hpp"
#include "instance.hpp"
#include "solve_alns.hpp"

#include <filesystem>
#include <iostream>

void evolutionMT_ALNS(
    const ALNSParams &parameters,
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
);

#endif