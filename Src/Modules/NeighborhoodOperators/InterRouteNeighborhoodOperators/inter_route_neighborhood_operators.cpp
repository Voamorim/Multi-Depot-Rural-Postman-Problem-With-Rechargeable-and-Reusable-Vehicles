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

void rebuildIndices(
    const vector<Node>& route,
    vector<int>& depots_idx,
    vector<int>& req_edges_idx
);

pair<int, int> transferTripInterRoute(
    Solution2D& sol,
    const FO& fo,
    const Instance& instance,
    mt19937& gen
){
    if(instance.n_vehicles <= 1) return {-1, -1};

    // Seleciona os veiculos com pelo menos uma viagem
    vector<int> candidates;
    for(int v = 0; v < instance.n_vehicles; ++v){
        if(sol.depots_idx[v].size() <= 1 or sol.req_edges_idx[v].empty()) continue;
    
        candidates.push_back(v);
    }

    if(candidates.empty()) return {-1, -1};

    // Escolhe o veículo de origem pelo método da roleta, favorecendo os veículos com maior
    // makespan
    int src_vehicle = vehicleRoulette(fo.vehicle_times, instance, gen, false, 2.0);

    // Seleciona uma viagem que cubra ao menos uma arsta obrigatoria
    vector<pair<int, int>> candidate_trips;
    for(int d = 0; d < (int) sol.depots_idx[src_vehicle].size() - 1; ++d){
        int l = sol.depots_idx[src_vehicle][d];
        int r = sol.depots_idx[src_vehicle][d+1];

        bool has_rqe = false;
        for(int i = l + 1; i < r; ++i){
            if(sol.vechicle_routes[src_vehicle][i].type == REQ_EDGE){
                has_rqe = true;
                break;
            }
        }
        
        if(has_rqe){
            candidate_trips.push_back(make_pair(l, r));
        }
    }
    
    if(candidate_trips.empty()) return {-1, -1};

    int cand_trip_idx = getRandomInteger(0, candidate_trips.size() - 1, gen);
    int l, r;
    tie(l, r) = candidate_trips[cand_trip_idx];

    vector<Node> trip (
        sol.vechicle_routes[src_vehicle].begin() + l + 1,
        sol.vechicle_routes[src_vehicle].begin() + r + 1
    );
    sol.vechicle_routes[src_vehicle].erase(
        sol.vechicle_routes[src_vehicle].begin() + l + 1,
        sol.vechicle_routes[src_vehicle].begin() + r + 1
    );

    rebuildIndices(
        sol.vechicle_routes[src_vehicle],
        sol.depots_idx[src_vehicle],
        sol.req_edges_idx[src_vehicle]
    );

    // Escolhe o veículo de destino pelo método da roleta, favorecendo os veículos de menor 
    // makespan
    int dest_vehicle;
    do {
        dest_vehicle = vehicleRoulette(fo.vehicle_times, instance, gen, true, 2.0);
    } while (dest_vehicle == src_vehicle);

    for(const Node& node : trip){
        if(node.type == DEPOT)
            sol.depots_idx[dest_vehicle].push_back(sol.vechicle_routes[dest_vehicle].size());
        else 
            sol.req_edges_idx[dest_vehicle].push_back(sol.vechicle_routes[dest_vehicle].size());
        sol.vechicle_routes[dest_vehicle].push_back(node);
    }

    return {src_vehicle, dest_vehicle};
}

void rebuildIndices(
    const vector<Node>& route,
    vector<int>& depots_idx,
    vector<int>& req_edges_idx
){
    depots_idx.clear();
    req_edges_idx.clear();

    for(int i = 0; i < route.size(); ++i){
        if(route[i].type == DEPOT){
            depots_idx.push_back(i);
        } else {
            req_edges_idx.push_back(i);
        }
    }
    return;
}