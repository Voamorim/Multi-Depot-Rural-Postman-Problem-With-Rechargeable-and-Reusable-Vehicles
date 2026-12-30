#include "vns.hpp"

tuple<FO, Solution2D> solveMT_VNS(
    const VNSParams &parameters, 
    Graph& graph, 
    const Instance &instance, 
    CsvBuilder* evolution_csv,
    mt19937& gen,
    const bool verbose
){
    string label = "Metaheuristica MT+VNS para o problema MD-RPP-RRV";
    Timer timer(label, not verbose);

    if(verbose){
        cout << "Aplicando a Heuristica MT para o problema MD-RPP-RRV..." << endl << endl;
    }
    
    // Aplica a heuristica MT
    auto [mt_fo, mt_solution] = solveMT(graph, instance, false);

    if(verbose){
        cout << "=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << endl;
        cout << "          Solucao da Heuristica MT            " << endl;
        cout << "=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << endl;
        cout << " -> Makespan: " << mt_fo.makespan << endl;
        cout << " -> Feasible: " << mt_fo.feasible << endl << endl;

        timer.elapsed();
    }

    // Converte a solucao 3d para 2d para aplicar o VNS
    Solution2D initial_solution = convert3dSolutionTo2d(mt_solution, instance);
    auto mt_vns_solution = vns(
        initial_solution,
        parameters.VNSMax,
        parameters.VMax,
        parameters.VNDMax,
        graph,
        instance,
        evolution_csv,
        gen,
        timer,
        verbose
    );
    FO mt_vns_fo = evaluateSolution2D(mt_vns_solution, graph, instance);

    if(verbose){
        cout << "=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << endl;
        cout << "               Solucao do MT+VNS              " << endl;
        cout << "=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << endl;
        cout << " -> Makespan: " << mt_vns_fo.makespan << endl;
        cout << " -> Feasible: " << mt_vns_fo.feasible << endl; 
        cout << " -> Melhora ao MT: " << mt_fo.makespan - mt_vns_fo.makespan << endl << endl;

        timer.elapsed();
    }

    return make_tuple(mt_vns_fo, mt_vns_solution);
}

void evolutionMT_VNS(
    const VNSParams &parameters, 
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
){
    filesystem::path csv_path = Paths::getEvolutionCsv(instance_set, instance_id, VNS_METAHEURISTIC);
    const vector<string> csv_labels = {
        "Iteration",
        "Makespan",
        "Fitness",
        "Feasible"
    };
    CsvBuilder* evolution_csv = new CsvBuilder(csv_path, csv_labels);

    solveMT_VNS(
        parameters,
        graph,
        instance,
        evolution_csv,
        gen,
        verbose
    );

    delete evolution_csv;
    return;
}

void factorialTestMT_VNS(
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
){
    // Inicializa tabela csv
    filesystem::path csv_path = Paths::getFactorialCsv(instance_set, instance_id, VNS_METAHEURISTIC);
    const vector<string> csv_labels = {
        "VNSMax",
        "VMax",
        "VNDMax",
        "FO",
        "Duracao"
    };
    CsvBuilder *csv_builder = new CsvBuilder(csv_path, csv_labels);

    // Define parametros de teste
    const vector<int> VNSMaxes      = {100, 200, 500, 1000};
    const vector<int> VMaxes        = {2, 5, 10, 20};
    const vector<int> VNDMaxes      = {10, 25, 50, 100};

    int configs = VNSMaxes.size() * VMaxes.size() * VNDMaxes.size();
    int i_config = 0;

    VNSParams params;
    for(const auto &VNSMax : VNSMaxes){
        for(const auto &VMax : VMaxes){
            for(const auto &VNDMax : VNDMaxes){
                params.VNSMax = VNSMax;
                params.VMax = VMax;
                params.VNDMax = VNDMax;

                const auto mt_vns_start = chrono::steady_clock::now();
                
                auto [fo, sol] = solveMT_VNS(
                    params,
                    graph,
                    instance,
                    NULL,
                    gen,
                    false 
                );

                if(verbose){
                    cout << "[INFO] Configuracao" << ++i_config << "/" << configs << " concluida!" << endl;
                }

                const auto mt_vns_end = chrono::steady_clock::now();
                const chrono::duration<double, milli> mt_vns_duration = mt_vns_end - mt_vns_start;

                vector<double> csv_values = {
                    (double) VNSMax,
                    (double) VMax,
                    (double) VNDMax,
                    (double) fo.makespan,
                    (double) mt_vns_duration.count()
                };

                csv_builder->addLine(csv_values);
            }
        }
    }

    if(verbose){
        cout << endl << "[INFO] Tabela " << csv_path << " construida com sucesso!" << endl;
    }

    delete csv_builder;
    return;
}

const int INTRA_ROUTE_NEIGHBORHOOD_OPERATORS = 6;

// Função para aplicar operador de vizinhança interno na rota
// de um veículo qualquer
void applyIntraRouteNeighborhoodOperator(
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
            int bottleneck_vehicle = max_element(best_fo.vehicle_times.begin(), best_fo.vehicle_times.end()) - best_fo.vehicle_times.begin();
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

int vehicleRoulette(
    const FO& fo,
    const Instance& instance,
    mt19937& gen,
    const double alpha = 2.0
);

void applyIntraRouteNeighborhoodOperator(
    Solution2D& sol,
    int vehicle,
    int op,
    const vector<vector<double>>& dist_matrix,
    const Instance& instance,
    mt19937& gen
){
    vector<Node>& route = sol.vechicle_routes[vehicle];

    switch(op){
        // Remove depósito intermediário entre duas viagens
        case 1:
            tripMerge(
                route,
                sol.depots_idx[vehicle],
                sol.req_edges_idx[vehicle],
                gen
            );
            break;

        // 2-opt 
        case 2:
            twoOptRoute(
                route,
                sol.depots_idx[vehicle],
                sol.req_edges_idx[vehicle],
                instance,
                gen
            );
            break;

        // Inversão de aresta obrigatória
        case 3:
            invertRequiredEdge(
                route, 
                sol.req_edges_idx[vehicle],
                instance,
                gen
            );
            break;
        
        // Troca de nós intermediários dentro de uma mesma rota
        case 4:
            swapNodesRoute(
                route,
                sol.req_edges_idx[vehicle],
                sol.depots_idx[vehicle],
                gen
            );
            break;

        // Otimiza o último depósito da rota
        case 5:
            optimizeLastDepot(
                route,
                dist_matrix,
                instance
            );
            break;

        // Otimiza todos os depositos intermediarios pelos que minimizam
        // o makespan 
        case 6:
            optimizeIntermediateDepot(
                route,
                sol.depots_idx[vehicle],
                dist_matrix,
                instance
            );
            break;
        
        default:
            cerr << "Erro! Id de operador de vizinhanca intra route invalido!" << endl;
            break;
    }
    return;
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
    int intra_route_op = 1;

    int bottleneck_vehicle = max_element(sol_fo.vehicle_times.begin(), sol_fo.vehicle_times.end()) - sol_fo.vehicle_times.begin();

    while(intra_route_op <= INTRA_ROUTE_NEIGHBORHOOD_OPERATORS){
        bool improved = false;

        for(int i = 0; i < max_iterations_local_search; ++i){
            int vehicle = vehicleRoulette(sol_fo, instance, gen);

            Solution2D new_sol = sol;

            if(vehicle != bottleneck_vehicle){
                swapReqEdgesInterRoute(new_sol, instance, gen);
            }

            applyIntraRouteNeighborhoodOperator(
                new_sol,
                vehicle,
                intra_route_op,
                dist_matrix,
                instance,
                gen
            );

            FO new_fo = evaluateSolution2D(
                new_sol,
                graph, 
                instance
            );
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
            intra_route_op = 1;
        } else {
            intra_route_op += 1;
        } 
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
        swapReqEdgesInterRoute(
            perturbed_sol,
            instance,
            gen
        );

        int vehicle = getRandomInteger(0, instance.n_vehicles-1, gen);

        // Pula veículos ociosos
        if(perturbed_sol.vechicle_routes[vehicle].size() <= -1) continue;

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

int vehicleRoulette(
    const FO& fo,
    const Instance& instance,
    mt19937& gen,
    const double alpha
){
    vector<int> candidates;
    vector<double> acc_prob;
    candidates.reserve(instance.n_vehicles);
    acc_prob.reserve(instance.n_vehicles);

    double prob_sum = 0.0;
    for(int v = 0; v < instance.n_vehicles; ++v){
        if(fo.vehicle_times[v] == 0.0) continue;

        prob_sum += pow(fo.vehicle_times[v], alpha);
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

void addLineVnsEvolutionCsv(
    CsvBuilder* evolution_csv,
    const int iteration,
    const FO& fo,
    const Penalties& penalties
){
    if(not evolution_csv) return;

    vector<double> values = {
        (double) iteration,
        (double) fo.makespan,
        (double) fo.getFitness(penalties),
        (double) fo.feasible
    };
    evolution_csv->addLine(values);
}