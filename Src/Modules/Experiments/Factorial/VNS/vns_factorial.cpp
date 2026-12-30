#include "vns_factorial.hpp"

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