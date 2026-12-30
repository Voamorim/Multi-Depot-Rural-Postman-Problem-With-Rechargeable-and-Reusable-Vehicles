#include "vns_evolution.hpp"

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