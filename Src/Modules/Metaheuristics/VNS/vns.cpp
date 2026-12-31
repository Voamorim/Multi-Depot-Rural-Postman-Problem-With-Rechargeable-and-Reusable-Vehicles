#include "vns.hpp"

const int INTRA_ROUTE_NEIGHBORHOOD_OPERATORS = 5;

// Função para aplicar operador de vizinhança interno na rota
// de um veículo qualquer
bool applyIntraRouteNeighborhoodOperator(
    Solution2D& sol,
    int vehicle,
    int op,
    const vector<vector<double>>& dist_matrix,
    const Instance& instance,
    mt19937& gen
);

// Busca Local: Variable Neighborhood Descent (VND)
void vnd(
    Solution2D& sol,
    FO& sol_fo,
    const int max_iterations_local_search,
    const Penalties &penalties,
    Graph& graph,
    const Instance& instance,
    mt19937& gen
);

// Perturbação
Solution2D perturbation(
    const Solution2D &curr_sol,
    const int k,
    const vector<vector<double>>& dist_matrix,
    const Instance& instance,
    mt19937& gen
);

// Altera vizinhança
void updateNeighborhood(
    Solution2D &best_sol,
    FO &best_fo,
    const Solution2D &new_sol,
    const FO& new_fo,
    const Penalties &penalties,
    int &k,
    bool &improved,
    Timer& timer,
    const bool verbose
);

void addLineVnsEvolutionCsv(
    CsvBuilder* evolution_csv,
    const int iteration,
    const FO& fo,
    const Penalties& penalties
);

// VNS (Variable Neighborhood Search)
Solution2D vns(
    const Solution2D &initial_sol,
    const int VNSMax,
    const int VMax,
    const int VNDMax,
    Graph& graph,
    const Instance& instance,
    CsvBuilder* evolution_csv,
    mt19937& gen,
    Timer& timer,
    const bool verbose
){
    const Penalties penalties = getPenalties(instance);
    const vector<vector<double>>& dist_matrix = graph.getDistMatrix();

    Solution2D best_sol = initial_sol;
    FO best_fo = evaluateSolution2D(best_sol, graph, instance);

    addLineVnsEvolutionCsv(evolution_csv, 0, best_fo, penalties);

    // Aplica busca local na solucao inicial
    vnd(best_sol, best_fo, VNDMax, penalties, graph, instance, gen);

    addLineVnsEvolutionCsv(evolution_csv, 1, best_fo, penalties);

    int iterations_without_improvement = 0;

    int it = 2;
    while(true){
        if(iterations_without_improvement >= VNSMax){
            if(verbose){
                cout << "Criterio de parada por estagnacao acionado!" << endl;
                timer.elapsed();
                cout << endl;
            }
            break;
        }

        bool improved = false;
        int k = 1;

        while(k <= VMax){
            // Perturbação
            Solution2D new_sol = perturbation(
                best_sol, 
                k, 
                dist_matrix, 
                instance, 
                gen
            );
            FO new_fo = evaluateSolution2D(new_sol, graph, instance);

            vnd(new_sol, new_fo, VNDMax, penalties, graph, instance, gen);

            // Altera Vizinhança
            updateNeighborhood(best_sol, best_fo, new_sol, new_fo, penalties, k, improved, timer, verbose);
        }

        if(improved){
            iterations_without_improvement = 0;
        } else {
            iterations_without_improvement += 1;
        }

        addLineVnsEvolutionCsv(evolution_csv, it, best_fo, penalties);

        it += 1;
    }

    return best_sol;
}

bool applyIntraRouteNeighborhoodOperator(
    Solution2D& sol,
    int vehicle,
    int op,
    const vector<vector<double>>& dist_matrix,
    const Instance& instance,
    mt19937& gen
){
    vector<Node>& route = sol.vechicle_routes[vehicle];

    bool applied = false;
    switch(op){
        // Remove depósito intermediário entre duas viagens
        case 1:
            applied = tripMerge(
                route,
                sol.depots_idx[vehicle],
                sol.req_edges_idx[vehicle],
                gen
            );
            break;

        // 3-opt
        case 2:
            applied = threeOptRoute(
                route,
                sol.depots_idx[vehicle],
                sol.req_edges_idx[vehicle],
                instance,
                gen
            );
            break;

        // 2-opt 
        case 3:
            applied = twoOptRoute(
                route,
                sol.depots_idx[vehicle],
                sol.req_edges_idx[vehicle],
                instance,
                gen
            );
            break;

        // Inversão de aresta obrigatória
        case 4:
            applied = invertRequiredEdge(
                route, 
                sol.req_edges_idx[vehicle],
                instance,
                gen
            );
            break;
        
        // Troca de nós intermediários dentro de uma mesma rota
        case 5:
            applied = swapNodesRoute(
                route,
                sol.req_edges_idx[vehicle],
                sol.depots_idx[vehicle],
                gen
            );
            break;

        default:
            cerr << "[ERRO] Id de operador de vizinhanca intra-route invalido!" << endl;
            break;
    }
    return applied;
}

// Busca Local: Variable Neighborhood Descent (VND)
void vnd(
    Solution2D& sol,
    FO& sol_fo,
    const int max_iterations_local_search,
    const Penalties &penalties,
    Graph& graph,
    const Instance& instance,
    mt19937& gen
){
    const vector<vector<double>>& dist_matrix = graph.getDistMatrix();

    double best_fit = sol_fo.getFitness(penalties);
    int intra_route_op = 0;

    while(intra_route_op <= INTRA_ROUTE_NEIGHBORHOOD_OPERATORS){
        bool improved = false;

        // Pula os operadores de vizinhanca exclusivos para instancias nao direcionadas
        if(instance.directed and intra_route_op == 3) {
            intra_route_op += 1;
            continue;
        }

        for(int i = 0; i < max_iterations_local_search; ++i){
            int vehicle = vehicleRoulette(sol_fo.vehicle_times, instance, gen, false, 2.0);

            Solution2D new_sol = sol;

            if(intra_route_op == 0){
                double p = getRandomFloat(gen);

                if(p < 0.3){
                    auto [src, dest] = transferTripInterRoute(
                        new_sol,
                        sol_fo,
                        instance,
                        gen
                    );
                    if(src == -1 and dest == -1) continue;
                } else {
                    bool applied = swapReqEdgesInterRoute(
                        new_sol,
                        instance,
                        gen
                    );

                    if(not applied) continue;
                }

            } else {
                bool applied = applyIntraRouteNeighborhoodOperator(
                    new_sol,
                    vehicle,
                    intra_route_op,
                    dist_matrix,
                    instance,
                    gen
                );

                if(not applied) continue;
            }

            FO new_fo = evaluateSolution2D(
                new_sol,
                graph, 
                instance
            );

            if(!new_fo.feasible){
                for(int v = 0; v < instance.n_vehicles; ++v){
                    optimizeIntermediateDepot(
                        sol.vechicle_routes[v],
                        sol.depots_idx[v],
                        dist_matrix,
                        instance
                    );
                    
                    optimizeLastDepot(
                        sol.vechicle_routes[v],
                        dist_matrix,
                        instance
                    );
                }

                new_fo = evaluateSolution2D(
                    new_sol,
                    graph, 
                    instance
                );
            }

            double new_fit = new_fo.getFitness(penalties);
            if(new_fit < best_fit - EPS){
                sol = new_sol;
                sol_fo = new_fo;
                best_fit = new_fit;
                improved = true;
                break;
            }
        }

        if(improved){
            intra_route_op = 0;
        } else {
            intra_route_op += 1;
        } 
    }

    // Otimiza os depositos intermediarios e finais de toda a frota
    for(int v = 0; v < instance.n_vehicles; ++v){
        optimizeIntermediateDepot(
            sol.vechicle_routes[v],
            sol.depots_idx[v],
            dist_matrix,
            instance
        );
        
        optimizeLastDepot(
            sol.vechicle_routes[v],
            dist_matrix,
            instance
        );
    }
    return;
}

Solution2D perturbation(
    const Solution2D &curr_sol,
    const int k,
    const vector<vector<double>>& dist_matrix,
    const Instance& instance,
    mt19937& gen
){
    Solution2D perturbed_sol = curr_sol;
    for(int i = 0; i < k; ++i){
        swapReqEdgesInterRoute(perturbed_sol, instance, gen);

        int vehicle = getRandomInteger(0, instance.n_vehicles-1, gen);

        // Pula veículos ociosos
        if(perturbed_sol.vechicle_routes[vehicle].size() <= 1) continue;

        int intra_route_op = getRandomInteger(1, INTRA_ROUTE_NEIGHBORHOOD_OPERATORS, gen);
        applyIntraRouteNeighborhoodOperator(
            perturbed_sol, 
            vehicle, 
            intra_route_op, 
            dist_matrix, 
            instance,
            gen
        );
    }

    return perturbed_sol;
}

void updateNeighborhood(
    Solution2D &best_sol,
    FO &best_fo,
    const Solution2D &new_sol,
    const FO& new_fo,
    const Penalties &penalties,
    int &k,
    bool &improved,
    Timer& timer,
    const bool verbose
){
    double best_fitness = best_fo.getFitness(penalties);
    double new_fitness = new_fo.getFitness(penalties);

    if(new_fitness < best_fitness - EPS){
        best_sol = new_sol;
        best_fo = new_fo;
        k = 1;
        improved = true;

        if(verbose){
            cout << "=-=-=- Nova melhor solucao encontrada! =-=-=-=-" << endl;
            timer.elapsed();
            cout << endl;
        }
    } else {
        k += 1;
    }
}