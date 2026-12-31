#include "neighborhood_operators_utils.hpp"

int vehicleRoulette(
    const vector<double> vehicle_times,
    const Instance& instance,
    mt19937& gen,
    const bool inverse,
    const double alpha 
){
    vector<int> candidates;
    vector<double> acc_prob;

    candidates.reserve(instance.n_vehicles);
    acc_prob.reserve(instance.n_vehicles);

    double prob_sum = 0.0;
    for(int v = 0; v < instance.n_vehicles; ++v){
        if(vehicle_times[v] == 0.0){
            // probabilidade = inf
            if(inverse){
                return v;
            } else {
                continue;
            }
        }

        double prob = pow(vehicle_times[v], alpha);
        prob_sum += inverse ? 1 / prob : prob;
        acc_prob.push_back(prob_sum);
        candidates.push_back(v);
    }

    if(candidates.empty()){
        return getRandomInteger(0, instance.n_vehicles-1, gen);
    }

    double p = getRandomFloat(gen) * prob_sum;
    auto it = upper_bound(acc_prob.begin(), acc_prob.end(), p);
    int idx = it - acc_prob.begin();
    idx = idx == acc_prob.size() ? idx - 1 : idx;

    return candidates[idx];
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