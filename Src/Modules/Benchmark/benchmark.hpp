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

const int N_RUNS = 10;

void fullBenchmark(
    const char instance_set, 
    mt19937& gen, 
    const bool verbose
);

void mtBenchmark(
    const char instance_set,
    const bool verbose
);

void vnsBenchmark(
    const char instance_set,
    mt19937&gen,
    const bool verbose
);

void alnsBenchmark(
    const char instance_set,
    mt19937&gen,
    const bool verbose
);

#endif