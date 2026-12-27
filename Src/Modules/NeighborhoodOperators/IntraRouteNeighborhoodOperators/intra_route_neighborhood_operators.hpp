#ifndef INTRA_ROUTE_NEIGHBORHOOD_OPERATORS_HPP 
#define INTRA_ROUTE_NEIGHBORHOOD_OPERATORS_HPP 

#include <vector>
#include <algorithm>
#include <random>

#include "md_rpp_rrv.hpp"
#include "rand.hpp"

// Troca a posição de dois nós intermediários aleatórios dentro de uma rota
void swapNodesRoute(
    vector<Node> &trip, 
    vector<int>& req_edges_idx,
    vector<int>& depots_idx,
    mt19937& gen
);

// Inverte o sentido de aresta obrigatória aleatória
void invertRequiredEdge(
    vector<Node> &trip, 
    const vector<int>& req_edges_idx, 
    const Instance& instance,
    mt19937& gen
);

// Troca um depósito intermediário por um depósito qualquer pertencente
// ao conjunto de depósitos
void depotSwap(
    vector<Node> &trip, 
    const vector<int> &depots_idx, 
    const Instance& instance, 
    mt19937& gen
);

// Otimiza a escolha de um depósito intermediário entre viagens, minimizando
// o makespan
void optimizeIntermediateDepot(
    vector<Node> &trip,
    const vector<int>& depots_idx,
    const vector<vector<double>>& dist_matrix,
    const Instance& instance
);

// Remove um depósito intermediário entre duas viagens consecutivas
void tripMerge(
    vector<Node> &trip, 
    vector<int>& depots_idx,
    vector<int>& req_edges_idx,
    mt19937& gen
);

// Troca o depósito final da rota pelo depósito mais próximo do penúltimo
// vertice 
void optimizeLastDepot(
    vector<Node> &trip,
    const vector<vector<double>>& dist_matrix,
    const Instance& instance
);

// 2-opt
void twoOptRoute(
    vector<Node> &trip,
    vector<int>& depots_idx,
    vector<int>& req_edges_idx,
    const Instance& instance,
    mt19937& gen
);

#endif