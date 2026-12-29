#include "alns.hpp"

const double MIN_ROULETTE_WEIGHT = 0.05;
const double SIGMA_1 = 33.0; // Nova melhor solução global
const double SIGMA_2 = 13.0; // Melhorou a solução corrente
const double SIGMA_3 = 3.0;  // Solução pior aceita pelo critério de aceitação (nesse caso apenas o SA)

tuple<FO, Solution2D> solveMT_ALNS(
    const ALNSParams& parameters,
    Graph &graph, 
    const Instance &instance, 
    CsvBuilder* evolution_csv,
    mt19937& gen, 
    const bool verbose
){
    string label = "Metaheuristica MT+ALNS para o problema MD-RPP-RRV";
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

    // Converte a solucao 3d para 2d para aplicar o ALNS
    Solution2D initial_solution = convert3dSolutionTo2d(mt_solution, instance);

    auto mt_alns_solution = alns(
        initial_solution,
        parameters,
        graph,
        evolution_csv,
        instance,
        gen 
    );
    FO mt_alns_fo = evaluateSolution2D(mt_alns_solution, graph, instance);

    if(verbose){
        cout << "=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << endl;
        cout << "              Solucao do MT+ALNS              " << endl;
        cout << "=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-" << endl;
        cout << " -> Makespan: " << mt_alns_fo.makespan << endl;
        cout << " -> Feasible: " << mt_alns_fo.feasible << endl; 
        cout << " -> Melhora ao MT: " << mt_fo.makespan - mt_alns_fo.makespan << endl << endl;

        timer.elapsed();
    }

    return make_tuple(mt_alns_fo, mt_alns_solution);
}

void evolutionMT_ALNS(
    const ALNSParams &parameters,
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
){
    filesystem::path csv_path = Paths::getEvolutionCsv(instance_set, instance_id, ALNS_METAHEURISTIC);
    const vector<string> csv_labels = {
        "Iteration",
        "Makespan",
        "Fitness",
        "Feasible"
    };
    CsvBuilder* evolution_csv = new CsvBuilder(csv_path, csv_labels);

    solveMT_ALNS(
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

void factorialTestMT_ALNS(
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
){
    // Inicializa tabela csv 
    filesystem::path csv_path = Paths::getFactorialCsv(instance_set, instance_id, ALNS_METAHEURISTIC);
    const vector<string> csv_labels = {
        "Iterations",
        "Alpha",
        "ReactionFactor",
        "FO",
        "Duracao"
    };
    CsvBuilder *csv_builder = new CsvBuilder(csv_path, csv_labels);

    const vector<int> iteration_levels          = {25, 50, 75, 100};
    const vector<double> alpha_levels           = {0.85, 0.90, 0.95, 0.97};
    const vector<double> reaction_factor_levels = {0.05, 0.10, 0.20, 0.30};

    int configs = iteration_levels.size() * alpha_levels.size() * reaction_factor_levels.size();
    int i_config = 0;

    ALNSParams params;
    for(const auto &iterations : iteration_levels){
        for(const auto &alpha : alpha_levels){
            for(const auto &reaction_factor : reaction_factor_levels){
                params.Iterations = iterations;
                params.Alpha = alpha;
                params.ReactionFactor = reaction_factor;

                const auto alns_start = chrono::steady_clock::now();

                auto [fo, sol] = solveMT_ALNS(
                    params,
                    graph,
                    instance,
                    NULL,
                    gen,
                    false
                );

                if(verbose){
                    cout << "[INFO] Configuracao " << ++i_config << "/" << configs << " concluida!" << endl;
                }
                
                const auto alns_end = chrono::steady_clock::now();
                const chrono::duration<double, milli> alns_duration = alns_end - alns_start;

                vector<double> csv_values = {
                    (double) iterations,
                    (double) alpha,
                    (double) reaction_factor,
                    (double) fo.makespan,
                    (double) alns_duration.count()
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

AdaptiveRoulette::AdaptiveRoulette(int num_operators, double initial_weight)
    : weights(num_operators, initial_weight),
      scores(num_operators, 0.0),
      uses(num_operators, 0) {}

int AdaptiveRoulette::select(mt19937& gen) const {
    double total_weight = 0.0;
    for (double w : weights) {
        total_weight += w;
    }

    uniform_real_distribution<double> dist(0.0, total_weight);
    double r = dist(gen);

    double cumulative = 0.0;
    for (int i = 0; i < (int)weights.size(); ++i) {
        cumulative += weights[i];
        if (r <= cumulative) {
            return i;
        }
    }

    return (int)weights.size() - 1;
}

void AdaptiveRoulette::recordUse(int op_idx, double reward) {
    uses[op_idx] += 1;
    scores[op_idx] += reward;
}

void AdaptiveRoulette::updateWeights(double reaction_factor, double min_weight) {
    for (int i = 0; i < (int)weights.size(); ++i) {
        if (uses[i] > 0) {
            double avg_score = scores[i] / (double)uses[i];
            weights[i] = (1.0 - reaction_factor) * weights[i] + reaction_factor * avg_score;
            if (weights[i] < min_weight) {
                weights[i] = min_weight;
            }
        }
        scores[i] = 0.0;
        uses[i] = 0;
    }
}

double stochastic(double fo_new_value, double curr_value, double temp) {
    return std::exp((curr_value - fo_new_value) / temp);
}

vector<Node> shawRemoval(
    Solution2D& solution,
    Graph& graph,
    const Instance& instance,
    mt19937& gen,
    int q,
    double p
) {
    struct ReqEdgeCandidate {
        int vehicle;
        int pos;
        Node node;
        double weight;
    };

    // Coleta todas as arestas obrigatórias presentes na solução atual
    vector<ReqEdgeCandidate> candidates;
    int num_vehicles = solution.vechicle_routes.size();

    for (int v = 0; v < num_vehicles; ++v) {
        const vector<Node>& route = solution.vechicle_routes[v];
        for (int pos = 0; pos < (int)route.size(); ++pos) {
            if (route[pos].type == REQ_EDGE) {
                double w = graph.getEdge(route[pos].v, route[pos].u);
                candidates.push_back({v, pos, route[pos], w});
            }
        }
    }

    if (candidates.empty() or q <= 0) {
        return {};
    }

    q = min(q, (int)candidates.size());

    const vector<vector<double>>& dist_matrix = graph.getDistMatrix();
    const double INF = numeric_limits<double>::max();

    // Fatores de normalização para manter distância e peso na escala [0, 1]
    double max_dist = 0.0;
    int n_vertices = graph.getNumVertices();
    for (int u = 1; u <= n_vertices; ++u) {
        for (int w = 1; w <= n_vertices; ++w) {
            if (dist_matrix[u][w] < INF and dist_matrix[u][w] > max_dist) {
                max_dist = dist_matrix[u][w];
            }
        }
    }
    if (max_dist <= EPS) max_dist = 1.0;

    double max_weight = 0.0;
    for (const auto& cand : candidates) {
        if (cand.weight > max_weight) {
            max_weight = cand.weight;
        }
    }
    if (max_weight <= EPS) max_weight = 1.0;

    // Pesos dos termos de similaridade R(i, j): menor valor = mais relacionadas
    const double PHI = 9.0; // proximidade espacial no grafo
    const double CHI = 2.0; // diferença de custo/peso da aresta
    const double PSI = 3.0; // msemo veículo ou veículos distintos

    auto calcRelatedness = [&](const ReqEdgeCandidate& a, const ReqEdgeCandidate& b) -> double {
        double edge_dist;
        if (!instance.directed) {
            edge_dist = min({
                dist_matrix[a.node.v][b.node.v],
                dist_matrix[a.node.v][b.node.u],
                dist_matrix[a.node.u][b.node.v],
                dist_matrix[a.node.u][b.node.u]
            });
        } else {
            edge_dist = min({
                dist_matrix[a.node.u][b.node.v],
                dist_matrix[b.node.u][a.node.v],
                dist_matrix[a.node.v][b.node.v],
                dist_matrix[a.node.u][b.node.u]
            });
        }

        double norm_dist = (edge_dist >= INF) ? 1.0 : (edge_dist / max_dist);
        double norm_weight = abs(a.weight - b.weight) / max_weight;
        double diff_vehicle = (a.vehicle == b.vehicle) ? 0.0 :1.0;

        return PHI * norm_dist + CHI * norm_weight + PSI *diff_vehicle;
    };

    vector<int> selected_indices;
    selected_indices.reserve(q);
    vector<bool> is_selected(candidates.size(), false);

    // Escolhe a primeira aresta (semente) de forma uniforme
    int seed_idx = getRandomInteger(0, (int)candidates.size() - 1, gen);
    selected_indices.push_back(seed_idx);
    is_selected[seed_idx] = true;

    uniform_real_distribution<double> real_dis(0.0, 1.0);

    while ((int)selected_indices.size() < q) {
        int ref_pos = getRandomInteger(0, (int)selected_indices.size() - 1, gen);
        const ReqEdgeCandidate& ref_edge = candidates[selected_indices[ref_pos]];

        vector<pair<double, int>> relatedness_list;
        relatedness_list.reserve(candidates.size() - selected_indices.size());

        for (int i = 0; i < (int)candidates.size(); ++i) {
            if (is_selected[i]) continue;
            double rel = calcRelatedness(ref_edge, candidates[i]);
            relatedness_list.push_back({rel, i});
        }

        sort(relatedness_list.begin(), relatedness_list.end());

        // Seleção controlada pelo grau de determinismo p (y^p)
        double y = real_dis(gen);
        int chosen_rank = min(
            (int)(pow(y, p) * relatedness_list.size()),
            (int)relatedness_list.size() - 1
        );

        int chosen_idx = relatedness_list[chosen_rank].second;
        selected_indices.push_back(chosen_idx);
        is_selected[chosen_idx] = true;
    }

    // Marca as posições que serão removidas de cada rota
    vector<vector<bool>> to_remove(num_vehicles);
    for (int v = 0; v < num_vehicles; ++v) {
        to_remove[v].assign(solution.vechicle_routes[v].size(), false);
    }

    vector<Node> removed_nodes;
    removed_nodes.reserve(q);

    for (int idx : selected_indices) {
        const ReqEdgeCandidate& item = candidates[idx];
        to_remove[item.vehicle][item.pos] = true;
        removed_nodes.push_back(item.node);
    }

    // Remove as arestas selecionadas, limpa depósitos consecutivos e atualiza índices da Solution2D
    solution.depots_idx.assign(num_vehicles, {});
    solution.req_edges_idx.assign(num_vehicles, {});

    for (int v = 0; v < num_vehicles; ++v) {
        const vector<Node>& old_route = solution.vechicle_routes[v];
        vector<Node> new_route;
        new_route.reserve(old_route.size());

        for (int pos = 0; pos < (int)old_route.size(); ++pos) {
            if (to_remove[v][pos]) continue;

            const Node& curr = old_route[pos];

            if (curr.type == DEPOT and !new_route.empty() and new_route.back().type == DEPOT) {
                continue;
            }

            new_route.push_back(curr);
        }

        if (new_route.size() > 1) {
            for (int pos = 0; pos < (int)new_route.size(); ++pos) {
                if (new_route[pos].type == DEPOT) {
                    solution.depots_idx[v].push_back(pos);
                } else {
                    solution.req_edges_idx[v].push_back(pos);
                }
            }
        }

        solution.vechicle_routes[v] = std::move(new_route);
    }

    return removed_nodes;
}

vector<Node> worstRemoval(
    Solution2D& solution,
    Graph& graph,
    const Instance& instance,
    mt19937& gen,
    int q,
    double p ) {
    if (q <= 0) {
        return {};
    }

    const vector<vector<double>>& dist_matrix = graph.getDistMatrix();
    const Penalties penalties = getPenalties(instance);
    const double INF = numeric_limits<double>::max();
    int num_vehicles = solution.vechicle_routes.size();

    // Avalia (tempo_total, penalidade) de uma rota simulando a remoção de skip_pos
    // e o colapso de depósitos consecutivos sem alocar memória
    auto evalRouteSkipping = [&](const vector<Node>& route, int skip_pos) -> pair<double, double> {
        Node last_kept;
        int kept_count = 0;

        double total_dur = 0.0;
        double penalty_cost = 0.0;
        int trips_cnt = 0;

        int prev_v = -1;
        double trip_dur = 0.0;
        bool has_move = false;

        for (int idx = 0; idx < (int)route.size(); ++idx) {
            if (idx == skip_pos) continue;

            const Node& curr = route[idx];
            if (kept_count > 0 and curr.type == DEPOT and last_kept.type == DEPOT) {
                continue;
            }

            if (kept_count == 0) {
                prev_v = curr.v;
            } else {
                if (prev_v != curr.v) {
                    double d = dist_matrix[prev_v][curr.v];
                    if (d >= INF) {
                        penalty_cost += penalties.missing_edges;
                    } else {
                        trip_dur += d;
                        has_move = true;
                    }
                }

                if (curr.type == REQ_EDGE) {
                    trip_dur += graph.getEdge(curr.v, curr.u);
                    has_move = true;
                    prev_v = curr.u;
                } else {
                    if (has_move) {
                        if (trip_dur > instance.capacity + EPS) {
                            penalty_cost += (trip_dur - instance.capacity) * penalties.battery_excess;
                        }
                        total_dur += trip_dur;
                        trips_cnt += 1;
                    }
                    trip_dur = 0.0;
                    has_move = false;
                    prev_v = curr.v;
                }
            }

            last_kept = curr;
            kept_count += 1;
        }

        if (kept_count <= 1) {
            return {0.0, 0.0};
        }

        double recharge = (trips_cnt > 1) ? (trips_cnt - 1) * instance.recharge_time : 0.0;
        return {total_dur + recharge, penalty_cost};
    };

    vector<double> veh_times(num_vehicles, 0.0);
    vector<double> veh_penalties(num_vehicles, 0.0);
    for (int v = 0; v < num_vehicles; ++v) {
        tie(veh_times[v], veh_penalties[v]) = evalRouteSkipping(solution.vechicle_routes[v], -1);
    }

    uniform_real_distribution<double> real_dis(0.0, 1.0);
    vector<Node> removed_nodes;
    removed_nodes.reserve(q);

    while ((int)removed_nodes.size() < q) {
        double curr_makespan = 0.0;
        for (int v = 0; v < num_vehicles; ++v) {
            curr_makespan = max(curr_makespan, veh_times[v]);
        }

        struct WorstCandidate {
            double cost;
            int vehicle;
            int pos;
        };

        vector<WorstCandidate> candidates;

        for (int v = 0; v < num_vehicles; ++v) {
            const vector<Node>& route = solution.vechicle_routes[v];
            if (route.size() <= 1) continue;

            double other_max_time = 0.0;
            for (int k = 0; k < num_vehicles; ++k) {
                if (k != v) {
                    other_max_time = max(other_max_time, veh_times[k]);
                }
            }

            double load_ratio = (curr_makespan > EPS) ? (veh_times[v] / curr_makespan) : 1.0;

            for (int pos = 0; pos < (int)route.size(); ++pos) {
                if (route[pos].type != REQ_EDGE) continue;

                auto [new_time, new_pen] = evalRouteSkipping(route, pos);
                double new_makespan = max(other_max_time, new_time);

                double delta_penalty = veh_penalties[v] - new_pen;
                double delta_makespan = curr_makespan - new_makespan;
                double delta_veh_time = veh_times[v] - new_time;

                // Prioriza arestas que geram excesso de bateria, aumentam o makespan
                // ou causam grandes desvios/recargas extras nos veículos mais carregados
                double removal_score = delta_penalty + delta_makespan + (0.5 + 0.5 * load_ratio) * delta_veh_time;
                candidates.push_back({removal_score, v, pos});
            }
        }

        if (candidates.empty()) {
            break;
        }

        sort(candidates.begin(), candidates.end(), [](const WorstCandidate& a, const WorstCandidate& b) {
            return a.cost > b.cost;
        });

        double y = real_dis(gen);
        int chosen_rank = min(
            (int)(pow(y, p) * candidates.size()),
            (int)candidates.size() - 1
        );

        int target_v = candidates[chosen_rank].vehicle;
        int target_pos = candidates[chosen_rank].pos;

        removed_nodes.push_back(solution.vechicle_routes[target_v][target_pos]);

        const vector<Node>& old_route = solution.vechicle_routes[target_v];
        vector<Node> new_route;
        new_route.reserve(old_route.size());

        for (int pos = 0; pos < (int)old_route.size(); ++pos) {
            if (pos == target_pos) continue;

            const Node& curr = old_route[pos];
            if (curr.type == DEPOT and !new_route.empty() and new_route.back().type == DEPOT) {
                continue;
            }
            new_route.push_back(curr);
        }

        solution.vechicle_routes[target_v] = std::move(new_route);
        tie(veh_times[target_v], veh_penalties[target_v]) = evalRouteSkipping(solution.vechicle_routes[target_v], -1);
    }

    // Atualiza os vetores auxiliares de índices da Solution2D
    solution.depots_idx.assign(num_vehicles, {});
    solution.req_edges_idx.assign(num_vehicles, {});

    for (int v = 0; v < num_vehicles; ++v) {
        const vector<Node>& route = solution.vechicle_routes[v];
        if (route.size() > 1) {
            for (int pos = 0; pos < (int)route.size(); ++pos) {
                if (route[pos].type == DEPOT) {
                    solution.depots_idx[v].push_back(pos);
                } else {
                    solution.req_edges_idx[v].push_back(pos);
                }
            }
        }
    }

    return removed_nodes;
}

vector<Node> randomRemoval(
    Solution2D& solution,
    mt19937& gen,
    int q ) {
    struct ReqEdgePos {
        int vehicle;
        int pos;
        Node node;
    };

    int num_vehicles = solution.vechicle_routes.size();
    vector<ReqEdgePos> candidates;

    for (int v = 0; v < num_vehicles; ++v) {
        const vector<Node>& route = solution.vechicle_routes[v];
        for (int pos = 0; pos < (int)route.size(); ++pos) {
            if (route[pos].type == REQ_EDGE) {
                candidates.push_back({v, pos, route[pos]});
            }
        }
    }

    if (candidates.empty() or q <= 0) {
        return {};
    }

    q = min(q, (int)candidates.size());

    // Fisher-Yates parcial: sorteia q arestas distintas de forma uniforme em O(q)
    for (int i = 0; i < q; ++i) {
        int rand_idx = getRandomInteger(i, (int)candidates.size() - 1, gen);
        swap(candidates[i], candidates[rand_idx]);
    }

    vector<vector<bool>> to_remove(num_vehicles);
    for (int v = 0; v < num_vehicles; ++v) {
        to_remove[v].assign(solution.vechicle_routes[v].size(), false);
    }

    vector<Node> removed_nodes;
    removed_nodes.reserve(q);

    for (int i = 0; i < q; ++i) {
        const ReqEdgePos& item = candidates[i];
        to_remove[item.vehicle][item.pos] = true;
        removed_nodes.push_back(item.node);
    }

    // Reconstrói rotas limpando depósitos consecutivos e atualiza índices da Solution2D
    solution.depots_idx.assign(num_vehicles, {});
    solution.req_edges_idx.assign(num_vehicles, {});

    for (int v = 0; v < num_vehicles; ++v) {
        const vector<Node>& old_route = solution.vechicle_routes[v];
        vector<Node> new_route;
        new_route.reserve(old_route.size());

        for (int pos = 0; pos < (int)old_route.size(); ++pos) {
            if (to_remove[v][pos]) continue;

            const Node& curr = old_route[pos];
            if (curr.type == DEPOT and !new_route.empty() and new_route.back().type == DEPOT) {
                continue;
            }

            new_route.push_back(curr);
        }

        if (new_route.size() > 1) {
            for (int pos = 0; pos < (int)new_route.size(); ++pos) {
                if (new_route[pos].type == DEPOT) {
                    solution.depots_idx[v].push_back(pos);
                } else {
                    solution.req_edges_idx[v].push_back(pos);
                }
            }
        }

        solution.vechicle_routes[v] = std::move(new_route);
    }

    return removed_nodes;
}

Solution2D greedyInsertion(
    Solution2D solution,
    const vector<Node>& removed,
    Graph& graph,
    const Instance& instance ) {
    if (removed.empty()) {
        return solution;
    }

    enum InsertionMoveType {
        NONE,
        IDLE_NEW_TRIP,
        DIRECT_INSERT,
        APPEND_NEW_TRIP,
        SPLIT_BEFORE,
        SPLIT_AFTER,
        FALLBACK_APPEND
    };

    struct InsertionMove {
        InsertionMoveType type = NONE;
        int rem_idx = -1;
        int vehicle = -1;
        int pos = -1;
        Node edge_node;
        int depot_id = -1;
        int final_depot_id = -1;

        double delta_penalty = numeric_limits<double>::max();
        double new_makespan = numeric_limits<double>::max();
        double delta_time = numeric_limits<double>::max();
    };

    const vector<vector<double>>& dist_matrix = graph.getDistMatrix();
    const Penalties penalties = getPenalties(instance);
    const double INF = numeric_limits<double>::max();

    int num_vehicles = solution.vechicle_routes.size();
    vector<Node> remaining = removed;

    // Calcula o tempo total (deslocamento + recargas) de um veículo igual a evaluateSolution2D
    auto computeVehicleTime = [&](const vector<Node>& route) -> double {
        if (route.size() <= 1) return 0.0;

        double total_dur = 0.0;
        int trips_cnt = 0;
        int prev_v = route[0].v;
        double trip_dur = 0.0;
        bool has_move = false;

        for (int idx = 1; idx < (int)route.size(); ++idx) {
            const Node& curr = route[idx];
            if (prev_v != curr.v) {
                double d = dist_matrix[prev_v][curr.v];
                if (d < INF) {
                    trip_dur += d;
                    has_move = true;
                }
            }

            if (curr.type == REQ_EDGE) {
                trip_dur += graph.getEdge(curr.v, curr.u);
                has_move = true;
                prev_v = curr.u;
            } else {
                if (has_move) {
                    total_dur += trip_dur;
                    trips_cnt += 1;
                }
                trip_dur = 0.0;
                has_move = false;
                prev_v = curr.v;
            }
        }

        double recharge = (trips_cnt > 1) ? (trips_cnt - 1) * instance.recharge_time : 0.0;
        return total_dur + recharge;
    };

    // Compara dois candidatos priorizando: 1) menor penalidade (viabilidade de bateria),
    // 2) menor makespan resultante, 3) menor incremento real de tempo no veículo
    auto isBetterMove = [](const InsertionMove& cand, const InsertionMove& best) -> bool {
        if (best.type == NONE) return true;
        if (abs(cand.delta_penalty - best.delta_penalty) > EPS) {
            return cand.delta_penalty < best.delta_penalty;
        }
        if (abs(cand.new_makespan - best.new_makespan) > EPS) {
            return cand.new_makespan < best.new_makespan;
        }
        return cand.delta_time < best.delta_time - EPS;
    };

    vector<double> vehicle_times(num_vehicles, 0.0);
    for (int veh = 0; veh < num_vehicles; ++veh) {
        vehicle_times[veh] = computeVehicleTime(solution.vechicle_routes[veh]);
    }

    while (!remaining.empty()) {
        InsertionMove best_move;

        for (int veh = 0; veh < num_vehicles; ++veh) {
            const vector<Node>& route = solution.vechicle_routes[veh];
            int route_len = route.size();

            double other_max_time = 0.0;
            for (int k = 0; k < num_vehicles; ++k) {
                if (k != veh) {
                    other_max_time = max(other_max_time, vehicle_times[k]);
                }
            }

            auto tryRegisterMove = [&](InsertionMove cand) {
                cand.new_makespan = max(other_max_time, vehicle_times[veh] + cand.delta_time);
                if (isBetterMove(cand, best_move)) {
                    best_move = cand;
                }
            };

            // Caso 1: Veículo ocioso
            if (route_len <= 1) {
                int d0 = route.empty() ? instance.initial_depots[veh] : route[0].v;

                for (int rem_idx = 0; rem_idx < (int)remaining.size(); ++rem_idx) {
                    const Node& base_edge = remaining[rem_idx];
                    int max_orient = (!instance.directed and base_edge.v != base_edge.u) ? 2 : 1;

                    for (int orient = 0; orient < max_orient; ++orient) {
                        int x = (orient == 0) ? base_edge.v : base_edge.u;
                        int y = (orient == 0) ? base_edge.u : base_edge.v;

                        if (dist_matrix[d0][x] >= INF) continue;
                        auto [dist_y_dend, d_end] = getNearestDepot(y, dist_matrix, instance);
                        if (d_end == -1 or dist_y_dend >= INF) continue;

                        double w_xy = graph.getEdge(x, y);
                        double trip_dur = dist_matrix[d0][x] + w_xy + dist_y_dend;
                        double excess = max(0.0, trip_dur - instance.capacity);

                        InsertionMove cand;
                        cand.type = IDLE_NEW_TRIP;
                        cand.rem_idx = rem_idx;
                        cand.vehicle = veh;
                        cand.pos = 1;
                        cand.edge_node = {REQ_EDGE, x, y, base_edge.edge_id};
                        cand.depot_id = d_end;
                        cand.delta_penalty = excess * penalties.battery_excess;
                        cand.delta_time = trip_dur;
                        tryRegisterMove(cand);
                    }
                }
                continue;
            }

            //veiculo ativo: identifica os intervalos d_start, d_end de cada viagem
            vector<int> dep_positions;
            for (int idx = 0; idx < route_len; ++idx) {
                if (route[idx].type == DEPOT) {
                    dep_positions.push_back(idx);
                }
            }

            vector<double> pref(route_len, 0.0);
            vector<double> suff(route_len, 0.0);

            for (int t = 0; t + 1 < (int)dep_positions.size(); ++t) {
                int d_start = dep_positions[t];
                int d_end = dep_positions[t + 1];
                if (d_end <= d_start + 1) continue;

                pref[d_start] = 0.0;
                for (int k = d_start + 1; k < d_end; ++k) {
                    double step_d = dist_matrix[route[k - 1].u][route[k].v];
                    if (pref[k - 1] >= INF or step_d >= INF) {
                        pref[k] = INF;
                    } else {
                        pref[k] = pref[k - 1] + step_d + graph.getEdge(route[k].v, route[k].u);
                    }
                }

                suff[d_end] = 0.0;
                for (int k = d_end - 1; k >= d_start + 1; --k) {
                    double step_d = dist_matrix[route[k].u][route[k + 1].v];
                    if (suff[k + 1] >= INF or step_d >= INF) {
                        suff[k] = INF;
                    } else {
                        suff[k] = graph.getEdge(route[k].v, route[k].u) + step_d + suff[k + 1];
                    }
                }

                double last_d = dist_matrix[route[d_end - 1].u][route[d_end].v];
                double old_trip_dur = (pref[d_end - 1] >= INF or last_d >= INF) ? INF : (pref[d_end - 1] + last_d);
                if (old_trip_dur >= INF) continue;

                double old_excess = max(0.0, old_trip_dur - instance.capacity);

                for (int rem_idx = 0; rem_idx < (int)remaining.size(); ++rem_idx) {
                    const Node& base_edge = remaining[rem_idx];
                    int max_orient = (!instance.directed and base_edge.v != base_edge.u) ? 2 : 1;

                    for (int orient = 0; orient < max_orient; ++orient) {
                        int x = (orient == 0) ? base_edge.v : base_edge.u;
                        int y = (orient == 0) ? base_edge.u : base_edge.v;
                        double w_xy = graph.getEdge(x, y);
                        auto [dist_y_dbest, d_best] = getNearestDepot(y, dist_matrix, instance);

                        for (int pos = d_start + 1; pos <= d_end; ++pos) {
                            if (pref[pos - 1] >= INF or suff[pos] >= INF) continue;

                            const Node& prev_node = route[pos - 1];
                            const Node& next_node = route[pos];
                            bool is_route_end = (pos == route_len - 1);

                            // Caso 2: Inserção direta dentro da viagem
                            double d_prev_x = dist_matrix[prev_node.u][x];
                            double d_y_next = is_route_end ? dist_y_dbest : dist_matrix[y][next_node.v];
                            int updated_final_depot = is_route_end ? d_best : -1;

                            if (d_prev_x < INF and d_y_next < INF and (!is_route_end or d_best != -1)) {
                                double new_trip_dur = pref[pos - 1] + d_prev_x + w_xy + d_y_next + suff[pos];
                                double new_excess = max(0.0, new_trip_dur - instance.capacity);

                                InsertionMove cand;
                                cand.type = DIRECT_INSERT;
                                cand.rem_idx = rem_idx;
                                cand.vehicle = veh;
                                cand.pos = pos;
                                cand.edge_node = {REQ_EDGE, x, y, base_edge.edge_id};
                                cand.final_depot_id = updated_final_depot;
                                cand.delta_penalty = (new_excess - old_excess) * penalties.battery_excess;
                                cand.delta_time = new_trip_dur - old_trip_dur;
                                tryRegisterMove(cand);
                            }

                            // Caso 3a: Dividir viagem inserindo depósito de recarga antes da nova aresta
                            if (pos > d_start + 1 and d_y_next < INF and (!is_route_end or d_best != -1)) {
                                for (int d_split : instance.depots_vec) {
                                    double d_prev_split = dist_matrix[prev_node.u][d_split];
                                    double d_split_x = dist_matrix[d_split][x];
                                    if (d_prev_split >= INF or d_split_x >= INF) continue;

                                    double t1 = pref[pos - 1] + d_prev_split;
                                    double t2 = d_split_x + w_xy + d_y_next + suff[pos];
                                    double new_excess = max(0.0, t1 - instance.capacity) + max(0.0, t2 - instance.capacity);

                                    InsertionMove cand;
                                    cand.type = SPLIT_BEFORE;
                                    cand.rem_idx = rem_idx;
                                    cand.vehicle = veh;
                                    cand.pos = pos;
                                    cand.edge_node = {REQ_EDGE, x, y, base_edge.edge_id};
                                    cand.depot_id = d_split;
                                    cand.final_depot_id = updated_final_depot;
                                    cand.delta_penalty = (new_excess - old_excess) * penalties.battery_excess;
                                    cand.delta_time = (t1 + t2 - old_trip_dur) + instance.recharge_time;
                                    tryRegisterMove(cand);
                                }
                            }

                            // Caso 3b:dividir viagem inserindo depósito de recarga depois da nova aresta
                            if (pos < d_end and d_prev_x < INF) {
                                for (int d_split : instance.depots_vec) {
                                    double d_y_split = dist_matrix[y][d_split];
                                    double d_split_next = dist_matrix[d_split][next_node.v];
                                    if (d_y_split >= INF or d_split_next >= INF) continue;

                                    double t1 = pref[pos - 1] + d_prev_x + w_xy + d_y_split;
                                    double t2 = d_split_next + suff[pos];
                                    double new_excess = max(0.0, t1 - instance.capacity) + max(0.0, t2 - instance.capacity);

                                    InsertionMove cand;
                                    cand.type = SPLIT_AFTER;
                                    cand.rem_idx = rem_idx;
                                    cand.vehicle = veh;
                                    cand.pos = pos;
                                    cand.edge_node = {REQ_EDGE, x, y, base_edge.edge_id};
                                    cand.depot_id = d_split;
                                    cand.delta_penalty = (new_excess - old_excess) * penalties.battery_excess;
                                    cand.delta_time = (t1 + t2 - old_trip_dur) + instance.recharge_time;
                                    tryRegisterMove(cand);
                                }
                            }
                        }
                    }
                }
            }

            // Caso 4: Criar uma nova viagem após o último depósito da rota atual
            int d_last = route.back().v;
            for (int rem_idx = 0; rem_idx < (int)remaining.size(); ++rem_idx) {
                const Node& base_edge = remaining[rem_idx];
                int max_orient = (!instance.directed and base_edge.v != base_edge.u) ? 2 : 1;

                for (int orient = 0; orient < max_orient; ++orient) {
                    int x = (orient == 0) ? base_edge.v : base_edge.u;
                    int y = (orient == 0) ? base_edge.u : base_edge.v;

                    if (dist_matrix[d_last][x] >= INF) continue;
                    auto [dist_y_dend, d_end] = getNearestDepot(y, dist_matrix, instance);
                    if (d_end == -1 or dist_y_dend >= INF) continue;

                    double w_xy = graph.getEdge(x, y);
                    double new_trip_dur = dist_matrix[d_last][x] + w_xy + dist_y_dend;
                    double excess = max(0.0, new_trip_dur - instance.capacity);

                    InsertionMove cand;
                    cand.type = APPEND_NEW_TRIP;
                    cand.rem_idx = rem_idx;
                    cand.vehicle = veh;
                    cand.pos = route_len;
                    cand.edge_node = {REQ_EDGE, x, y, base_edge.edge_id};
                    cand.depot_id = d_end;
                    cand.delta_penalty = excess * penalties.battery_excess;
                    cand.delta_time = instance.recharge_time + new_trip_dur;
                    tryRegisterMove(cand);
                }
            }
        }

        //sm caminho viavel
        if (best_move.type == NONE) {
            best_move.type = FALLBACK_APPEND;
            best_move.rem_idx = 0;
            best_move.vehicle = 0;
            best_move.edge_node = remaining[0];
        }

        // Aplica a melhor inserção encontrada na rota do veiculo escolhido
        vector<Node>& target_route = solution.vechicle_routes[best_move.vehicle];

        switch (best_move.type) {
            case IDLE_NEW_TRIP: {
                int d0 = target_route.empty() ? instance.initial_depots[best_move.vehicle] : target_route[0].v;
                target_route.clear();
                target_route.push_back({DEPOT, d0, d0, -1});
                target_route.push_back(best_move.edge_node);
                target_route.push_back({DEPOT, best_move.depot_id, best_move.depot_id, -1});
                break;
            }


            case DIRECT_INSERT: {
                if (best_move.final_depot_id != -1) {
                    target_route.back() = {DEPOT, best_move.final_depot_id, best_move.final_depot_id, -1};
                }
                target_route.insert(target_route.begin() + best_move.pos, best_move.edge_node);
                break;
            }
            case APPEND_NEW_TRIP: {
                target_route.push_back(best_move.edge_node);
                target_route.push_back({DEPOT, best_move.depot_id, best_move.depot_id, -1});
                break;
            }
            case SPLIT_BEFORE: {
                if (best_move.final_depot_id != -1) {
                    target_route.back() = {DEPOT, best_move.final_depot_id, best_move.final_depot_id, -1};
                }
                Node split_depot = {DEPOT, best_move.depot_id, best_move.depot_id, -1};
                target_route.insert(target_route.begin() + best_move.pos, {split_depot, best_move.edge_node});
                break;
            }

            
            case SPLIT_AFTER: {
                Node split_depot = {DEPOT, best_move.depot_id, best_move.depot_id, -1};
                target_route.insert(target_route.begin() + best_move.pos, {best_move.edge_node, split_depot});
                break;
            }
            case FALLBACK_APPEND:
            default: {
                if (target_route.size() <= 1) {
                    int d0 = target_route.empty() ? instance.initial_depots[best_move.vehicle] : target_route[0].v;
                    target_route.clear();
                    target_route.push_back({DEPOT, d0, d0, -1});
                    target_route.push_back(best_move.edge_node);
                    target_route.push_back({DEPOT, d0, d0, -1});
                } else {
                    int d_last = target_route.back().v;
                    target_route.push_back(best_move.edge_node);
                    target_route.push_back({DEPOT, d_last, d_last, -1});
                }
                break;
            }
        }

        vehicle_times[best_move.vehicle] = computeVehicleTime(target_route);
        remaining.erase(remaining.begin() + best_move.rem_idx);
    }

    solution.depots_idx.assign(num_vehicles, {});
    solution.req_edges_idx.assign(num_vehicles, {});

    for (int veh = 0; veh < num_vehicles; ++veh) {
        const vector<Node>& route = solution.vechicle_routes[veh];
        if (route.size() > 1) {
            for (int pos = 0; pos < (int)route.size(); ++pos) {
                if (route[pos].type == DEPOT) {
                    solution.depots_idx[veh].push_back(pos);
                } else {
                    solution.req_edges_idx[veh].push_back(pos);
                }
            }
        }
    }

    return solution;
}

Solution2D regretInsertion(
    Solution2D solution,
    const vector<Node>& removed,
    Graph& graph,
    const Instance& instance,
    int k_regret ) {

        
    if (removed.empty()) {
        return solution;
    }

    k_regret = max(1, k_regret);

    enum RegretMoveType {
        REG_NONE,
        REG_IDLE_NEW_TRIP,
        REG_DIRECT_INSERT,
        REG_APPEND_NEW_TRIP,
        REG_SPLIT_BEFORE,
        REG_SPLIT_AFTER,
        REG_FALLBACK_APPEND
    };

    struct RegretMove {
        RegretMoveType type = REG_NONE;
        int rem_idx = -1;
        int vehicle = -1;
        int pos = -1;
        Node edge_node;
        int depot_id = -1;
        int final_depot_id = -1;

        double delta_penalty = numeric_limits<double>::max();
        double new_makespan = numeric_limits<double>::max();
        double delta_time = numeric_limits<double>::max();
    };

    struct TripEvalInfo {
        int d_start;
        int d_end;
        double old_dur;
        double old_excess;
    };

    struct VehicleRouteCache {
        double total_time = 0.0;
        vector<TripEvalInfo> trips;
        vector<double> pref;
        vector<double> suff;
    };

    const vector<vector<double>>& dist_matrix = graph.getDistMatrix();
    const Penalties penalties = getPenalties(instance);
    const double INF = numeric_limits<double>::max();

    int num_vehicles = solution.vechicle_routes.size();
    double inv_vehicles = 1.0 / max(1, num_vehicles);
    vector<Node> remaining = removed;

    auto isBetterMove = [](const RegretMove& cand, const RegretMove& best) -> bool {
        if (best.type == REG_NONE) return true;
        if (abs(cand.delta_penalty - best.delta_penalty) > EPS) {
            return cand.delta_penalty < best.delta_penalty;
        }
        if (abs(cand.new_makespan - best.new_makespan) > EPS) {
            return cand.new_makespan < best.new_makespan;
        }
        return cand.delta_time < best.delta_time - EPS;
    };

    auto computeVehicleTime = [&](const vector<Node>& route) -> double {
        if (route.size() <= 1) return 0.0;

        double total_dur = 0.0;
        int trips_cnt = 0;
        int prev_v = route[0].v;
        double trip_dur = 0.0;
        bool has_move = false;

        for (int idx = 1; idx < (int)route.size(); ++idx) {
            const Node& curr = route[idx];
            if (prev_v != curr.v) {
                double d = dist_matrix[prev_v][curr.v];
                if (d < INF) {
                    trip_dur += d;
                    has_move = true;
                }
            }

            if (curr.type == REQ_EDGE) {
                trip_dur += graph.getEdge(curr.v, curr.u);
                has_move = true;
                prev_v = curr.u;
            } else {
                if (has_move) {
                    total_dur += trip_dur;
                    trips_cnt += 1;
                }
                trip_dur = 0.0;
                has_move = false;
                prev_v = curr.v;
            }
        }

        double recharge = (trips_cnt > 1) ? (trips_cnt - 1) * instance.recharge_time : 0.0;
        return total_dur + recharge;
    };

    auto buildCache = [&](const vector<Node>& route) -> VehicleRouteCache {
        VehicleRouteCache cache;
        cache.total_time = computeVehicleTime(route);

        int route_len = route.size();
        if (route_len <= 1) {
            return cache;
        }

        vector<int> dep_positions;
        for (int idx = 0; idx < route_len; ++idx) {
            if (route[idx].type == DEPOT) {
                dep_positions.push_back(idx);
            }
        }

        cache.pref.assign(route_len, 0.0);
        cache.suff.assign(route_len, 0.0);

        for (int t = 0; t + 1 < (int)dep_positions.size(); ++t) {
            int d_start = dep_positions[t];
            int d_end = dep_positions[t + 1];
            if (d_end <= d_start + 1) continue;

            cache.pref[d_start] = 0.0;
            for (int k = d_start + 1; k < d_end; ++k) {
                double step_d = dist_matrix[route[k - 1].u][route[k].v];
                if (cache.pref[k - 1] >= INF or step_d >= INF) {
                    cache.pref[k] = INF;
                } else {
                    cache.pref[k] = cache.pref[k - 1] + step_d + graph.getEdge(route[k].v, route[k].u);
                }
            }

            cache.suff[d_end] = 0.0;
            for (int k = d_end - 1; k >= d_start + 1; --k) {
                double step_d = dist_matrix[route[k].u][route[k + 1].v];
                if (cache.suff[k + 1] >= INF or step_d >= INF) {
                    cache.suff[k] = INF;
                } else {
                    cache.suff[k] = graph.getEdge(route[k].v, route[k].u) + step_d + cache.suff[k + 1];
                }
            }

            double last_d = dist_matrix[route[d_end - 1].u][route[d_end].v];
            double old_trip_dur = (cache.pref[d_end - 1] >= INF or last_d >= INF) ? INF : (cache.pref[d_end - 1] + last_d);
            if (old_trip_dur < INF) {
                double old_excess = max(0.0, old_trip_dur - instance.capacity);
                cache.trips.push_back({d_start, d_end, old_trip_dur, old_excess});
            }
        }

        return cache;
    };

    auto enumerateMovesOnVehicle = [&](
        int veh,
        int rem_idx,
        const Node& base_edge,
        double other_max_time,
        const VehicleRouteCache& cache,
        auto&& onMove
    ) {
        const vector<Node>& route = solution.vechicle_routes[veh];
        int route_len = route.size();
        int max_orient = (!instance.directed and base_edge.v != base_edge.u) ? 2 : 1;

        auto emitMove = [&](RegretMove cand, int slot_id) {
            cand.new_makespan = max(other_max_time, cache.total_time + cand.delta_time);
            onMove(cand, slot_id);
        };

        if (route_len <= 1) {
            int d0 = route.empty() ? instance.initial_depots[veh] : route[0].v;

            for (int orient = 0; orient < max_orient; ++orient) {
                int x = (orient == 0) ? base_edge.v : base_edge.u;
                int y = (orient == 0) ? base_edge.u : base_edge.v;

                if (dist_matrix[d0][x] >= INF) continue;
                auto [dist_y_dend, d_end] = getNearestDepot(y, dist_matrix, instance);
                if (d_end == -1 or dist_y_dend >= INF) continue;

                double w_xy = graph.getEdge(x, y);
                double trip_dur = dist_matrix[d0][x] + w_xy + dist_y_dend;
                double excess = max(0.0, trip_dur - instance.capacity);

                RegretMove cand;
                cand.type = REG_IDLE_NEW_TRIP;
                cand.rem_idx = rem_idx;
                cand.vehicle = veh;
                cand.pos = 1;
                cand.edge_node = {REQ_EDGE, x, y, base_edge.edge_id};
                cand.depot_id = d_end;
                cand.delta_penalty = excess * penalties.battery_excess;
                cand.delta_time = trip_dur;
                emitMove(cand, 0);
            }
            return;
        }

        int num_trips = cache.trips.size();
        for (int t = 0; t < num_trips; ++t) {
            const TripEvalInfo& trip_info = cache.trips[t];
            int d_start = trip_info.d_start;
            int d_end = trip_info.d_end;
            double old_trip_dur = trip_info.old_dur;
            double old_excess = trip_info.old_excess;

            for (int orient = 0; orient < max_orient; ++orient) {
                int x = (orient == 0) ? base_edge.v : base_edge.u;
                int y = (orient == 0) ? base_edge.u : base_edge.v;
                double w_xy = graph.getEdge(x, y);
                auto [dist_y_dbest, d_best] = getNearestDepot(y, dist_matrix, instance);

                for (int pos = d_start + 1; pos <= d_end; ++pos) {
                    if (cache.pref[pos - 1] >= INF or cache.suff[pos] >= INF) continue;

                    const Node& prev_node = route[pos - 1];
                    const Node& next_node = route[pos];
                    bool is_route_end = (pos == route_len - 1);

                    double d_prev_x = dist_matrix[prev_node.u][x];
                    double d_y_next = is_route_end ? dist_y_dbest : dist_matrix[y][next_node.v];
                    int updated_final_depot = is_route_end ? d_best : -1;

                    if (d_prev_x < INF and d_y_next < INF and (!is_route_end or d_best != -1)) {
                        double new_trip_dur = cache.pref[pos - 1] + d_prev_x + w_xy + d_y_next + cache.suff[pos];
                        double new_excess = max(0.0, new_trip_dur - instance.capacity);

                        RegretMove cand;
                        cand.type = REG_DIRECT_INSERT;
                        cand.rem_idx = rem_idx;
                        cand.vehicle = veh;
                        cand.pos = pos;
                        cand.edge_node = {REQ_EDGE, x, y, base_edge.edge_id};
                        cand.final_depot_id = updated_final_depot;
                        cand.delta_penalty = (new_excess - old_excess) * penalties.battery_excess;
                        cand.delta_time = new_trip_dur - old_trip_dur;
                        emitMove(cand, t);
                    }

                    if (pos > d_start + 1 and d_y_next < INF and (!is_route_end or d_best != -1)) {
                        for (int d_split : instance.depots_vec) {
                            double d_prev_split = dist_matrix[prev_node.u][d_split];
                            double d_split_x = dist_matrix[d_split][x];
                            if (d_prev_split >= INF or d_split_x >= INF) continue;

                            double t1 = cache.pref[pos - 1] + d_prev_split;
                            double t2 = d_split_x + w_xy + d_y_next + cache.suff[pos];
                            double new_excess = max(0.0, t1 - instance.capacity) + max(0.0, t2 - instance.capacity);

                            RegretMove cand;
                            cand.type = REG_SPLIT_BEFORE;
                            cand.rem_idx = rem_idx;
                            cand.vehicle = veh;
                            cand.pos = pos;
                            cand.edge_node = {REQ_EDGE, x, y, base_edge.edge_id};
                            cand.depot_id = d_split;
                            cand.final_depot_id = updated_final_depot;
                            cand.delta_penalty = (new_excess - old_excess) * penalties.battery_excess;
                            cand.delta_time = (t1 + t2 - old_trip_dur) + instance.recharge_time;
                            emitMove(cand, t);
                        }
                    }

                    if (pos < d_end and d_prev_x < INF) {
                        for (int d_split : instance.depots_vec) {
                            double d_y_split = dist_matrix[y][d_split];
                            double d_split_next = dist_matrix[d_split][next_node.v];
                            if (d_y_split >= INF or d_split_next >= INF) continue;

                            double t1 = cache.pref[pos - 1] + d_prev_x + w_xy + d_y_split;
                            double t2 = d_split_next + cache.suff[pos];
                            double new_excess = max(0.0, t1 - instance.capacity) + max(0.0, t2 - instance.capacity);

                            RegretMove cand;
                            cand.type = REG_SPLIT_AFTER;
                            cand.rem_idx = rem_idx;
                            cand.vehicle = veh;
                            cand.pos = pos;
                            cand.edge_node = {REQ_EDGE, x, y, base_edge.edge_id};
                            cand.depot_id = d_split;
                            cand.delta_penalty = (new_excess - old_excess) * penalties.battery_excess;
                            cand.delta_time = (t1 + t2 - old_trip_dur) + instance.recharge_time;
                            emitMove(cand, t);
                        }
                    }
                }
            }
        }

        int d_last = route.back().v;
        for (int orient = 0; orient < max_orient; ++orient) {
            int x = (orient == 0) ? base_edge.v : base_edge.u;
            int y = (orient == 0) ? base_edge.u : base_edge.v;

            if (dist_matrix[d_last][x] >= INF) continue;
            auto [dist_y_dend, d_end] = getNearestDepot(y, dist_matrix, instance);
            if (d_end == -1 or dist_y_dend >= INF) continue;

            double w_xy = graph.getEdge(x, y);
            double new_trip_dur = dist_matrix[d_last][x] + w_xy + dist_y_dend;
            double excess = max(0.0, new_trip_dur - instance.capacity);

            RegretMove cand;
            cand.type = REG_APPEND_NEW_TRIP;
            cand.rem_idx = rem_idx;
            cand.vehicle = veh;
            cand.pos = route_len;
            cand.edge_node = {REQ_EDGE, x, y, base_edge.edge_id};
            cand.depot_id = d_end;
            cand.delta_penalty = excess * penalties.battery_excess;
            cand.delta_time = instance.recharge_time + new_trip_dur;
            emitMove(cand, num_trips);
        }
    };

    vector<VehicleRouteCache> caches(num_vehicles);
    for (int veh = 0; veh < num_vehicles; ++veh) {
        caches[veh] = buildCache(solution.vechicle_routes[veh]);
    }

    while (!remaining.empty()) {
        double curr_makespan = 0.0;
        vector<double> other_max_times(num_vehicles, 0.0);
        for (int veh = 0; veh < num_vehicles; ++veh) {
            curr_makespan = max(curr_makespan, caches[veh].total_time);
            for (int k = 0; k < num_vehicles; ++k) {
                if (k != veh) {
                    other_max_times[veh] = max(other_max_times[veh], caches[k].total_time);
                }
            }
        }

        // Custo escalar da inserção: penalidade + aumento do makespan + incremento médio da frota
        auto calcMoveScalarCost = [&](const RegretMove& m) -> double {
            double delta_makespan = max(0.0, m.new_makespan - curr_makespan);
            return m.delta_penalty + delta_makespan + inv_vehicles * m.delta_time;
        };

        struct RegretChoice {
            bool valid = false;
            bool feasible_best = false;
            int capped_options = 0;
            double regret_value = -1.0;
            double best_cost = numeric_limits<double>::max();
            RegretMove best_move;
        };

        RegretChoice winner;

        for (int rem_idx = 0; rem_idx < (int)remaining.size(); ++rem_idx) {
            vector<pair<double, RegretMove>> options;

            if (num_vehicles > 1) {
                // Melhor inserção em cada veículo distinto
                for (int veh = 0; veh < num_vehicles; ++veh) {
                    RegretMove best_veh_move;
                    double best_veh_cost = INF;

                    enumerateMovesOnVehicle(
                        veh,
                        rem_idx,
                        remaining[rem_idx],
                        other_max_times[veh],
                        caches[veh],
                        [&](const RegretMove& cand, int) {
                            double c = calcMoveScalarCost(cand);
                            if (best_veh_move.type == REG_NONE or
                                c < best_veh_cost - EPS or
                                (abs(c - best_veh_cost) <= EPS and isBetterMove(cand, best_veh_move))) {
                                best_veh_cost = c;
                                best_veh_move = cand;
                            }
                        }
                    );

                    if (best_veh_move.type != REG_NONE) {
                        options.push_back({best_veh_cost, best_veh_move});
                    }
                }
            } else if (num_vehicles == 1) {
                // Caso de 1 único veículo: compara melhores viagens distintas (existentes + nova viagem)
                int num_slots = (int)caches[0].trips.size() + 1;
                vector<RegretMove> slot_moves(num_slots);
                vector<double> slot_costs(num_slots, INF);

                enumerateMovesOnVehicle(
                    0,
                    rem_idx,
                    remaining[rem_idx],
                    0.0,
                    caches[0],
                    [&](const RegretMove& cand, int slot_id) {
                        double c = calcMoveScalarCost(cand);
                        if (slot_moves[slot_id].type == REG_NONE or
                            c < slot_costs[slot_id] - EPS or
                            (abs(c - slot_costs[slot_id]) <= EPS and isBetterMove(cand, slot_moves[slot_id]))) {
                            slot_costs[slot_id] = c;
                            slot_moves[slot_id] = cand;
                        }
                    }
                );

                for (int s = 0; s < num_slots; ++s) {
                    if (slot_moves[s].type != REG_NONE) {
                        options.push_back({slot_costs[s], slot_moves[s]});
                    }
                }
            }

            if (options.empty()) {
                continue;
            }

            sort(options.begin(), options.end(), [&](const auto& a, const auto& b) {
                if (abs(a.first - b.first) > EPS) return a.first < b.first;
                return isBetterMove(a.second, b.second);
            });

            int capped = min((int)options.size(), k_regret);
            double c1 = options[0].first;
            double regret_val = 0.0;
            for (int r = 1; r < capped; ++r) {
                regret_val += (options[r].first - c1);
            }

            RegretChoice curr_choice;
            curr_choice.valid = true;
            curr_choice.feasible_best = (options[0].second.delta_penalty <= EPS);
            curr_choice.capped_options = capped;
            curr_choice.regret_value = regret_val;
            curr_choice.best_cost = c1;
            curr_choice.best_move = options[0].second;

            auto isBetterRegretChoice = [&](const RegretChoice& cand, const RegretChoice& best) -> bool {
                if (!best.valid) return true;
                if (cand.feasible_best != best.feasible_best) {
                    return cand.feasible_best;
                }
                if (cand.capped_options != best.capped_options) {
                    return cand.capped_options < best.capped_options;
                }
                if (abs(cand.regret_value - best.regret_value) > EPS) {
                    return cand.regret_value > best.regret_value;
                }
                if (abs(cand.best_cost - best.best_cost) > EPS) {
                    return cand.best_cost < best.best_cost;
                }
                return isBetterMove(cand.best_move, best.best_move);
            };

            if (isBetterRegretChoice(curr_choice, winner)) {
                winner = curr_choice;
            }
        }

        RegretMove chosen_move = winner.best_move;
        if (!winner.valid or chosen_move.type == REG_NONE) {
            chosen_move.type = REG_FALLBACK_APPEND;
            chosen_move.rem_idx = 0;
            chosen_move.vehicle = 0;
            chosen_move.edge_node = remaining[0];
        }

        vector<Node>& target_route = solution.vechicle_routes[chosen_move.vehicle];

        switch (chosen_move.type) {
            case REG_IDLE_NEW_TRIP: {
                int d0 = target_route.empty() ? instance.initial_depots[chosen_move.vehicle] : target_route[0].v;
                target_route.clear();
                target_route.push_back({DEPOT, d0, d0, -1});
                target_route.push_back(chosen_move.edge_node);
                target_route.push_back({DEPOT, chosen_move.depot_id, chosen_move.depot_id, -1});
                break;
            }
            case REG_DIRECT_INSERT: {
                if (chosen_move.final_depot_id != -1) {
                    target_route.back() = {DEPOT, chosen_move.final_depot_id, chosen_move.final_depot_id, -1};
                }
                target_route.insert(target_route.begin() + chosen_move.pos, chosen_move.edge_node);
                break;
            }
            case REG_APPEND_NEW_TRIP: {
                target_route.push_back(chosen_move.edge_node);
                target_route.push_back({DEPOT, chosen_move.depot_id, chosen_move.depot_id, -1});
                break;
            }
            case REG_SPLIT_BEFORE: {
                if (chosen_move.final_depot_id != -1) {
                    target_route.back() = {DEPOT, chosen_move.final_depot_id, chosen_move.final_depot_id, -1};
                }
                Node split_depot = {DEPOT, chosen_move.depot_id, chosen_move.depot_id, -1};
                target_route.insert(target_route.begin() + chosen_move.pos, {split_depot, chosen_move.edge_node});
                break;
            }
            case REG_SPLIT_AFTER: {
                Node split_depot = {DEPOT, chosen_move.depot_id, chosen_move.depot_id, -1};
                target_route.insert(target_route.begin() + chosen_move.pos, {chosen_move.edge_node, split_depot});
                break;
            }
            case REG_FALLBACK_APPEND:
            default: {
                if (target_route.size() <= 1) {
                    int d0 = target_route.empty() ? instance.initial_depots[chosen_move.vehicle] : target_route[0].v;
                    target_route.clear();
                    target_route.push_back({DEPOT, d0, d0, -1});
                    target_route.push_back(chosen_move.edge_node);
                    target_route.push_back({DEPOT, d0, d0, -1});
                } else {
                    int d_last = target_route.back().v;
                    target_route.push_back(chosen_move.edge_node);
                    target_route.push_back({DEPOT, d_last, d_last, -1});
                }
                break;
            }
        }

        caches[chosen_move.vehicle] = buildCache(target_route);
        remaining.erase(remaining.begin() + chosen_move.rem_idx);
    }

    solution.depots_idx.assign(num_vehicles, {});
    solution.req_edges_idx.assign(num_vehicles, {});

    for (int veh = 0; veh < num_vehicles; ++veh) {
        const vector<Node>& route = solution.vechicle_routes[veh];
        if (route.size() > 1) {
            for (int pos = 0; pos < (int)route.size(); ++pos) {
                if (route[pos].type == DEPOT) {
                    solution.depots_idx[veh].push_back(pos);
                } else {
                    solution.req_edges_idx[veh].push_back(pos);
                }
            }
        }
    }

    return solution;
}

void addLineAlnsEvolutionCsv(
    CsvBuilder* evolution_csv,
    const int iteration,
    const FO& fo,
    const Penalties& penalties
);

Solution2D alns(
    Solution2D solution_2d,
    const ALNSParams& parameters,
    Graph& graph,
    CsvBuilder* evolution_csv,
    const Instance& instance,
    mt19937& gen
) {
    const Penalties penalties = getPenalties(instance);

    Solution2D curr_solution = solution_2d;
    FO curr_fo = evaluateSolution2D(curr_solution, graph, instance);

    Solution2D best_solution = curr_solution;
    FO best_fo = curr_fo;

    AdaptiveRoulette destroy_roulette(3);
    AdaptiveRoulette repair_roulette(3);

    int max_q = max(1, min(15, (int)ceil(0.3 * instance.n_required_edges)));
    uniform_real_distribution<double> real_dis(0.0, 1.0);
    double temp = parameters.InitialTemp;

    addLineAlnsEvolutionCsv(evolution_csv, 0, best_fo, penalties);

    int it = 1;
    while (temp > parameters.MinTemp) {
        for (int iter = 0; iter < parameters.Iterations; ++iter) {
            int q = getRandomInteger(1, max_q, gen);
            int destroy_op = destroy_roulette.select(gen);
            int repair_op = repair_roulette.select(gen);

            Solution2D local_sol = curr_solution;
            vector<Node> removed;

            switch (destroy_op) {
                case 0:
                    removed = shawRemoval(local_sol, graph, instance, gen, q);
                    break;
                case 1:
                    removed = worstRemoval(local_sol, graph, instance, gen, q);
                    break;
                case 2:
                default:
                    removed = randomRemoval(local_sol, gen, q);
                    break;
            }

            switch (repair_op) {
                case 0:
                    local_sol = greedyInsertion(local_sol, removed, graph, instance);
                    break;
                case 1:
                    local_sol = regretInsertion(local_sol, removed, graph, instance, 2);
                    break;
                case 2:
                default:
                    local_sol = regretInsertion(local_sol, removed, graph, instance, 3);
                    break;
            }

            FO local_fo = evaluateSolution2D(local_sol, graph, instance);
            double local_fit = local_fo.getFitness(penalties);
            double curr_fit = curr_fo.getFitness(penalties);
            double reward = 0.0;

            if (local_fit < curr_fit - EPS) {
                curr_solution = local_sol;
                curr_fo = local_fo;

                if (local_fit < best_fo.getFitness(penalties) - EPS) {
                    best_solution = local_sol;
                    best_fo = local_fo;
                    reward = SIGMA_1;
                } else {
                    reward = SIGMA_2;
                }
            } else if (abs(local_fit - curr_fit) <= EPS) {
                curr_solution = local_sol;
                curr_fo = local_fo;
            } else {
                double r = real_dis(gen);
                if (r < stochastic(local_fit, curr_fit, temp)) {
                    curr_solution = local_sol;
                    curr_fo = local_fo;
                    reward = SIGMA_3;
                }
            }

            destroy_roulette.recordUse(destroy_op, reward);
            repair_roulette.recordUse(repair_op, reward);
        }

        destroy_roulette.updateWeights(parameters.ReactionFactor, MIN_ROULETTE_WEIGHT);
        repair_roulette.updateWeights(parameters.ReactionFactor, MIN_ROULETTE_WEIGHT);
        temp *= parameters.Alpha;

        addLineAlnsEvolutionCsv(evolution_csv, it++, best_fo, penalties);
    }

    return best_solution;
}

void addLineAlnsEvolutionCsv(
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