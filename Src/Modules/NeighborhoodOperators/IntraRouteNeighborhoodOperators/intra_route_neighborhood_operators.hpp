#ifndef INTRA_ROUTE_NEIGHBORHOOD_OPERATORS_HPP 
#define INTRA_ROUTE_NEIGHBORHOOD_OPERATORS_HPP 

#include <vector>
#include <algorithm>
#include <random>

#include "md_rpp_rrv.hpp"
#include "rand.hpp"
#include "neighborhood_operators_utils.hpp"

// Troca a posição de dois nós intermediários aleatórios dentro de uma rota
bool swapNodesRoute(
    vector<Node> &trip, 
    vector<int>& req_edges_idx,
    vector<int>& depots_idx,
    mt19937& gen
);

// Inverte o sentido de aresta obrigatória aleatória
bool invertRequiredEdge(
    vector<Node> &trip, 
    const vector<int>& req_edges_idx, 
    const Instance& instance,
    mt19937& gen
);

// Troca um depósito intermediário por um depósito qualquer pertencente
// ao conjunto de depósitos
bool depotSwap(
    vector<Node> &trip, 
    const vector<int> &depots_idx, 
    const Instance& instance, 
    mt19937& gen
);

// Otimiza a escolha de um depósito intermediário entre viagens, minimizando
// o makespan
bool optimizeIntermediateDepot(
    vector<Node> &trip,
    const vector<int>& depots_idx,
    const vector<vector<double>>& dist_matrix,
    const Instance& instance
);

// Remove um depósito intermediário entre duas viagens consecutivas
bool tripMerge(
    vector<Node> &trip, 
    vector<int>& depots_idx,
    vector<int>& req_edges_idx,
    mt19937& gen
);

// Troca o depósito final da rota pelo depósito mais próximo do penúltimo
// vertice 
bool optimizeLastDepot(
    vector<Node> &trip,
    const vector<vector<double>>& dist_matrix,
    const Instance& instance
);

// 2-opt
bool twoOptRoute(
    vector<Node> &trip,
    vector<int>& depots_idx,
    vector<int>& req_edges_idx,
    const Instance& instance,
    mt19937& gen
);

// 3-opt
bool threeOptRoute(
    vector<Node>& trip,
    vector<int>& depots_idx,
    vector<int>& req_edges_idx,
    const Instance& instance,
    mt19937& gen
);

#endif