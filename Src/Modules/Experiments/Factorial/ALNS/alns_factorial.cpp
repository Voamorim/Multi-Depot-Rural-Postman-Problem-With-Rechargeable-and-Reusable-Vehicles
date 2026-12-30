#include "alns_factorial.hpp"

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