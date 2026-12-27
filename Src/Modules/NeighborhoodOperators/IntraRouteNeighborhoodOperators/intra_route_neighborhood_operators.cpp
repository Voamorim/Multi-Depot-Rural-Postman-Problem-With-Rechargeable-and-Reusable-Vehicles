#include "intra_route_neighborhood_operators.hpp"

// Troca a posição de dois nós intermediários aleatórios dentro de uma rota
void swapNodesRoute(
    vector<Node> &trip, 
    vector<int>& req_edges_idx,
    vector<int>& depots_idx,
    mt19937& gen
){
    // Precisa de pelo menos 2 nós intermediários
    if(trip.size() < 4) return;

    // Desconsidera os depósitos de origem e de fim para esse operador
    int trip_size = trip.size() - 2;

    if(trip_size < 1) return;

    int node1_idx = getRandomInteger(1, trip_size, gen);
    int node2_idx;
    do{
        node2_idx = getRandomInteger(1, trip_size, gen);
    } while(node1_idx == node2_idx);

    // Mantém consistência de quais posições estão com depósitos e quais com
    // arestas obrigatórias
    if(trip[node1_idx].type != trip[node2_idx].type){
        int target_depot_pos, target_req_edge_pos;
        if(trip[node1_idx].type == DEPOT){
            target_depot_pos = node1_idx;
            target_req_edge_pos = node2_idx;
        } else {
            target_depot_pos = node2_idx;
            target_req_edge_pos = node1_idx;
        }
        
        int i = 0;
        while(depots_idx[i] != target_depot_pos){
            i+=1;
        }
        depots_idx[i] = target_req_edge_pos;
        
        i = 0;
        while(req_edges_idx[i] != target_req_edge_pos){
            i+=1;
        }
        req_edges_idx[i] = target_depot_pos;
    }

    swap(trip[node1_idx], trip[node2_idx]);
}

// Inverte o sentido de aresta obrigatória aleatória
void invertRequiredEdge(
    vector<Node> &trip, 
    const vector<int>& req_edges_idx, 
    const Instance& instance,
    mt19937& gen
){
    // Não inverte o sentido se o grafo for direcionado
    if(instance.directed or !req_edges_idx.size()) return;

    // Seleciona uma aresta obrigatória qualquer
    int i_edge = getRandomInteger(0, req_edges_idx.size()-1, gen);
    int node_pos = req_edges_idx[i_edge];

    // Troca o sentido da aresta
    swap(trip[node_pos].u, trip[node_pos].v);
}

// Troca um depósito intermediário por um depósito qualquer pertencente
// ao conjunto de depósitos
void depotSwap(
    vector<Node> &trip, 
    const vector<int> &depots_idx, 
    const Instance& instance, 
    mt19937& gen
){
    if(depots_idx.size() <= 2 or instance.depots.size() < 2) return;

    // Seleciona um depósito qualquer da rota
    int i_depot = getRandomInteger(0, depots_idx.size()-1, gen);
    int depot_node_pos = depots_idx[i_depot];

    // Troca o depósito por outro depósito qualquer
    int new_depot_idx = getRandomInteger(0, instance.depots_vec.size()-1, gen);
    int new_depot = instance.depots_vec[new_depot_idx];

    trip[depot_node_pos].v = new_depot;
    trip[depot_node_pos].u = new_depot;
}

void optimizeIntermediateDepot(
    vector<Node> &trip,
    const vector<int>& depots_idx,
    const vector<vector<double>>& dist_matrix,
    const Instance& instance
){
    if(depots_idx.size() <= 2) return;

    for(int i = 1; i < depots_idx.size() - 1; ++i){
        int pos = depots_idx[i];
        int prev_vertex = trip[pos-1].u;
        int next_vertex = trip[pos+1].v;
        
        double min_cost = numeric_limits<double>::max();
        int best_depot = trip[pos].v;

        for(const auto& depot : instance.depots){
            double d1 = dist_matrix[prev_vertex][depot];
            double d2 = dist_matrix[depot][next_vertex];

            if(d1 == numeric_limits<double>::max() or
               d2 == numeric_limits<double>::max()){
                continue;
            }

            if(d1 + d2 < min_cost){
                min_cost = d1 + d2;
                best_depot = depot;
            }
        }

        trip[pos].v = best_depot;
        trip[pos].u = best_depot;
    }
    return;
}

// Remove um depósito intermediário entre duas viagens consecutivas
void tripMerge(
    vector<Node> &trip, 
    vector<int>& depots_idx,
    vector<int>& req_edges_idx,
    mt19937& gen
){
    if(depots_idx.size() <= 2) return;

    int rand_depot_idx = getRandomInteger(1, depots_idx.size() - 2, gen);
    int pos = depots_idx[rand_depot_idx];

    depots_idx.erase(depots_idx.begin() + rand_depot_idx);
    trip.erase(trip.begin() + pos);

    // Atualiza os indices dos nos posteriores a posicao deletada
    for (int &i : depots_idx){
        if(i > pos) i -= 1;
    }
    for (int &i : req_edges_idx){
        if(i > pos) i -= 1;
    }
}

// Troca o depósito final da rota pelo depósito mais próximo do penúltimo
// vertice 
void optimizeLastDepot(
    vector<Node> &trip,
    const vector<vector<double>>& dist_matrix,
    const Instance& instance
){
    if(trip.size() < 2) return;

    int prev_vertex = trip[trip.size() - 2].u;

    auto [dist, final_depot] = getNearestDepot(prev_vertex, dist_matrix, instance);

    trip.back().v = final_depot;
    trip.back().u = final_depot;
    trip.back().type = DEPOT;
    trip.back().edge_id = -1;
}

void twoOptRoute(
    vector<Node> &trip,
    vector<int>& depots_idx,
    vector<int>& req_edges_idx,
    const Instance& instance,
    mt19937& gen
){
    if(trip.size() < 4) return;

    int point1 = getRandomInteger(1, trip.size()-2, gen);
    int point2;
    do{
        point2 = getRandomInteger(1, trip.size()-2, gen);
    } while(point1 == point2);

    if(point1 > point2) swap(point1, point2);

    reverse(trip.begin() + point1, trip.begin() + point2 + 1);

    // Reverte o sentido das arestas em instancias nao direcionadas
    if(not instance.directed){
        for(int i = point1; i <= point2; ++i){
            Node &node = trip[i];
            if(node.type == REQ_EDGE){
               swap(node.u, node.v);
            }
        }
    }

    // Atualiza os indices 
    for(auto &i : depots_idx){
        if(i >= point1 and i <= point2){
            i = (point2 + point1) - i;
        }
    }
    for(auto &i : req_edges_idx){
        if(i >= point1 and i <= point2){
            i = (point2 + point1) - i;
        }
    }
}
