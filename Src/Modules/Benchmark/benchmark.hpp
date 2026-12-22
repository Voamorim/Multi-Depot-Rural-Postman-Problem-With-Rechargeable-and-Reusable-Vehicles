#ifndef BENCHMARK_HPP
#define BENCHMARK_HPP

#include "alns.hpp"
#include "vns.hpp"
#include "graph.hpp"
#include "mt.hpp"
#include "paths.hpp"

#include <random>
#include <filesystem>
#include <string>

using namespace std;

void runAllInstances(
    char instance_set, 
    mt19937& gen, 
    const bool verbose
);

#endif