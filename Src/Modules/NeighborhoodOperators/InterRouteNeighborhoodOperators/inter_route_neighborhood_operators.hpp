#ifndef INTER_ROUTE_NEIGHBORHOOD_OPERATORS
#define INTER_ROUTE_NEIGHBORHOOD_OPERATORS

#include "neighborhood_operators_utils.hpp"
#include "instance.hpp"
#include "rand.hpp"
#include "md_rpp_rrv.hpp"
#include "evaluate.hpp"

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

// Transfere uma viagem de um veiculo para outro
pair<int, int> transferTripInterRoute(
    Solution2D& sol,
    const FO& fo,
    const Instance& instance,
    mt19937& gen
);

#endif