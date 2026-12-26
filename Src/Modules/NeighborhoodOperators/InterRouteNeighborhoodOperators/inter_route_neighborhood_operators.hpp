#ifndef INTER_ROUTE_NEIGHBORHOOD_OPERATORS
#define INTER_ROUTE_NEIGHBORHOOD_OPERATORS

#include "instance.hpp"
#include "rand.hpp"
#include "md_rpp_rrv.hpp"

#include <vector>
#include <algorithm>
#include <random>

using namespace std;

// Troca uma aresta obrigatoria aleatoria de entre dois veiculos
void swapReqEdgesInterRoute(
    Solution2D& solution,
    const Instance& instance,
    mt19937& gen
);

#endif