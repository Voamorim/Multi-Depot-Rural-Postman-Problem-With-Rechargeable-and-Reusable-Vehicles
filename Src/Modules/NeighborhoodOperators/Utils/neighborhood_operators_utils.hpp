#ifndef NEIGHBORHOOD_OPERATORS_UTILS_HPP
#define NEIGHBORHOOD_OPERATORS_UTILS_HPP

#include "rand.hpp"
#include "instance.hpp"
#include "md_rpp_rrv.hpp"

#include <vector>
#include <algorithm>
#include <random>

using namespace std;

int vehicleRoulette(
    const vector<double> vehicle_times,
    const Instance& instance,
    mt19937& gen,
    const bool inverse = false,
    const double alpha = 2.0
);

void rebuildIndices(
    const vector<Node>& route,
    vector<int>& depots_idx,
    vector<int>& req_edges_idx
);

#endif