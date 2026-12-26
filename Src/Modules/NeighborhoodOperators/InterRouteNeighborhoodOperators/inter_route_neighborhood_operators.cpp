#include "inter_route_neighborhood_operators.hpp"

// Troca uma aresta obrigatoria aleatoria de entre dois veiculos
void swapReqEdgesInterRoute(
    Solution2D& solution,
    const Instance& instance,
    mt19937& gen
){
    if(instance.n_vehicles <= 1) return;

    // Seleciona apenas os veiculos que cobrem ao menos uma aresta
    // obrigatoria
    vector<int> active_vehicles;
    for(int vehicle = 0; vehicle < instance.n_vehicles; ++vehicle){
        if(not solution.req_edges_idx[vehicle].empty()){
            active_vehicles.push_back(vehicle);
        }
    }

    // Nao e possivel aplicar troca
    if(active_vehicles.size() < 2) return;

    // Seleciona dois veiculos aleatorios
    int idx1 = getRandomInteger(0, (int) active_vehicles.size() - 1, gen);
    int idx2;
    do{
        idx2 = getRandomInteger(0, (int) active_vehicles.size() - 1, gen);
    } while(idx1 == idx2);

    int vehicle1 = active_vehicles[idx1];
    int vehicle2 = active_vehicles[idx2];

    // Seleciona duas arestas obrigatorias aleatorias de responsabilidade
    // de cada um dos veiculos 
    int rqe1_idx = getRandomInteger(0, (int) solution.req_edges_idx[vehicle1].size() - 1, gen);
    int rqe1 = solution.req_edges_idx[vehicle1][rqe1_idx];

    int rqe2_idx = getRandomInteger(0, (int) solution.req_edges_idx[vehicle2].size() - 1, gen);
    int rqe2 = solution.req_edges_idx[vehicle2][rqe2_idx];

    // Aplica o swap
    swap(solution.vechicle_routes[vehicle1][rqe1], solution.vechicle_routes[vehicle2][rqe2]);
}