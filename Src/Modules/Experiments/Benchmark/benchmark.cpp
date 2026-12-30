#include "benchmark.hpp"

vector<string> runMtBenchmnark (
    const string& instance_name,
    Graph& graph,
    const Instance& instance,
    Timer& timer
);

vector<string> runVnsBenchmark(
    const string& instance_name,
    Graph& graph,
    const Instance& instance,
    mt19937& gen,
    Timer& timer
);

vector<string> runAlnsBenchamark(
    const string& instance_name,
    Graph& graph,
    const Instance& instance,
    mt19937& gen,
    Timer& timer
);

void fullBenchmark(
    const char instance_set, 
    mt19937& gen, 
    const bool verbose
){
    filesystem::path instance_set_path = Paths::getInstanceSetDirPath(instance_set);
    vector<filesystem::path> instances = Paths::getAllInstances(instance_set_path);

    // Inicializa csv
    filesystem::path csv_path = Paths::getBenchmarkCsv(instance_set, ALL);

    const vector<string> csv_labels = {
        "Instance",
        "Method",
        "Runs",
        "FeasibleRuns",
        "BestFO",
        "AverageFO",
        "WorstFO",
        "AverageTimeMs"
    };
    CsvBuilder* csv_file = new CsvBuilder(csv_path, csv_labels);

    string label = "Benchmark de todos os metodos de solucao aplicado as instancias do Set "s + instance_set;
    Timer timer(label, not verbose);

    for(auto &instance_path : instances){
        filesystem::path ins_path = instance_path;
        string instance_name = ins_path.stem();

        // Le a instancia 
        ifstream curr_instance_file(instance_path);
        Instance instance = readInstance(curr_instance_file, instance_set);
        curr_instance_file.close();
        
        // Constroi o grafo e calcula as distancias minimas de todos para todos
        Graph graph = Graph();
        graph.buildGraph(instance);
        graph.calcDistMatrix();

        // -=-==-=-=-=-=-=-=-=- MT ==-=-=-=-=-=-=-=-=-
        vector<string> mt_values = runMtBenchmnark(
            instance_name,
            graph,
            instance,
            timer
        );
        csv_file->addLine(mt_values);

        // =-=-=-=-=-=-=-=-= VNS =-=-=-=-=-=-=-=-=-=-
        vector<string> vns_values = runVnsBenchmark(
            instance_name,
            graph,
            instance,
            gen,
            timer
        );
        csv_file->addLine(vns_values);

        // =-=-=-=-=-=-=-=-=- ALNS ==-=-=-=-=-=-=-=-=-=-
        vector<string> alns_values = runAlnsBenchamark(
            instance_name,
            graph,
            instance,
            gen,
            timer
        );
        csv_file->addLine(alns_values);
    }

    delete csv_file;
}

void mtBenchmark(
    const char instance_set,
    const bool verbose
){
    filesystem::path instance_set_path = Paths::getInstanceSetDirPath(instance_set);
    vector<filesystem::path> instances = Paths::getAllInstances(instance_set_path);

    // Inicializa csv
    filesystem::path csv_path = Paths::getBenchmarkCsv(instance_set, MT_HEURISTIC);

    const vector<string> csv_labels = {
        "Instance",
        "Method",
        "Runs",
        "FeasibleRuns",
        "BestFO",
        "AverageFO",
        "WorstFO",
        "AverageTimeMs"
    };
    CsvBuilder* csv_file = new CsvBuilder(csv_path, csv_labels);

    string label = "Benchmark da heuristica MT aplicado as instancias do Set "s + instance_set;
    Timer timer(label, not verbose);

    for(auto &instance_path : instances){
        filesystem::path ins_path = instance_path;
        string instance_name = ins_path.stem();

        // Le a instancia 
        ifstream curr_instance_file(instance_path);
        Instance instance = readInstance(curr_instance_file, instance_set);
        curr_instance_file.close();
        
        // Constroi o grafo e calcula as distancias minimas de todos para todos
        Graph graph = Graph();
        graph.buildGraph(instance);
        graph.calcDistMatrix();

        // -=-==-=-=-=-=-=-=-=- MT ==-=-=-=-=-=-=-=-=-
        vector<string> mt_values = runMtBenchmnark(
            instance_name,
            graph,
            instance,
            timer
        );
        csv_file->addLine(mt_values);
    }

    delete csv_file;
}

void vnsBenchmark(
    const char instance_set,
    mt19937&gen,
    const bool verbose
){
    filesystem::path instance_set_path = Paths::getInstanceSetDirPath(instance_set);
    vector<filesystem::path> instances = Paths::getAllInstances(instance_set_path);

    // Inicializa csv
    filesystem::path csv_path = Paths::getBenchmarkCsv(instance_set, VNS_METAHEURISTIC);

    const vector<string> csv_labels = {
        "Instance",
        "Method",
        "Runs",
        "FeasibleRuns",
        "BestFO",
        "AverageFO",
        "WorstFO",
        "AverageTimeMs"
    };
    CsvBuilder* csv_file = new CsvBuilder(csv_path, csv_labels);

    string label = "Benchmark da metaheuristica VNS aplicado as instancias do Set "s + instance_set;
    Timer timer(label, not verbose);

    for(auto &instance_path : instances){
        filesystem::path ins_path = instance_path;
        string instance_name = ins_path.stem();

        // Le a instancia 
        ifstream curr_instance_file(instance_path);
        Instance instance = readInstance(curr_instance_file, instance_set);
        curr_instance_file.close();
        
        // Constroi o grafo e calcula as distancias minimas de todos para todos
        Graph graph = Graph();
        graph.buildGraph(instance);
        graph.calcDistMatrix();

        // =-=-=-=-=-=-=-=-= VNS =-=-=-=-=-=-=-=-=-=-
        vector<string> vns_values = runVnsBenchmark(
            instance_name,
            graph,
            instance,
            gen,
            timer
        );
        csv_file->addLine(vns_values);
    }

    delete csv_file;
}

void alnsBenchmark(
    const char instance_set,
    mt19937&gen,
    const bool verbose
){
    filesystem::path instance_set_path = Paths::getInstanceSetDirPath(instance_set);
    vector<filesystem::path> instances = Paths::getAllInstances(instance_set_path);

    // Inicializa csv
    filesystem::path csv_path = Paths::getBenchmarkCsv(instance_set, ALNS_METAHEURISTIC);

    const vector<string> csv_labels = {
        "Instance",
        "Method",
        "Runs",
        "FeasibleRuns",
        "BestFO",
        "AverageFO",
        "WorstFO",
        "AverageTimeMs"
    };
    CsvBuilder* csv_file = new CsvBuilder(csv_path, csv_labels);

    string label = "Benchmark da ALNS aplicado as instancias do Set "s + instance_set;
    Timer timer(label, not verbose);

    for(auto &instance_path : instances){
        filesystem::path ins_path = instance_path;
        string instance_name = ins_path.stem();

        // Le a instancia 
        ifstream curr_instance_file(instance_path);
        Instance instance = readInstance(curr_instance_file, instance_set);
        curr_instance_file.close();
        
        // Constroi o grafo e calcula as distancias minimas de todos para todos
        Graph graph = Graph();
        graph.buildGraph(instance);
        graph.calcDistMatrix();

        // =-=-=-=-=-=-=-=-=- ALNS ==-=-=-=-=-=-=-=-=-=-
        vector<string> alns_values = runAlnsBenchamark(
            instance_name,
            graph,
            instance,
            gen,
            timer
        );
        csv_file->addLine(alns_values);
    }

    delete csv_file;
}

vector<string> runMtBenchmnark(
    const string& instance_name, 
    Graph& graph,
    const Instance& instance,
    Timer& timer
){
    double mt_begin = timer.getElapsed(); 
    auto [mt_fo, mt_sol] = solveMT(graph, instance, false);
    double mt_end = timer.getElapsed();

    vector<string> mt_values = {
        instance_name,
        "MT",
        "1",
        to_string(mt_fo.feasible ? 1 : 0),
        to_string(mt_fo.makespan),
        to_string(mt_fo.makespan),
        to_string(mt_fo.makespan),
        to_string(mt_end - mt_begin)
    };

    return mt_values;
}

vector<string> runVnsBenchmark(
    const string& instance_name,
    Graph& graph,
    const Instance& instance,
    mt19937& gen,
    Timer& timer
){
    VNSParams vns_params;

    int vns_feasible_runs = 0;
    double average_vns_makespan = 0.0;
    double vns_best_makespan = numeric_limits<double>::max();
    double vns_worst_makespan = numeric_limits<double>::min();
    double average_vns_duration = 0.0;

    for(int i = 0; i < N_RUNS; ++i){
        double vns_begin = timer.getElapsed();
        auto [vns_fo, vns_sol] = solveMT_VNS(vns_params, graph, instance, NULL, gen, false);
        double vns_end = timer.getElapsed();

        average_vns_duration += vns_end - vns_begin;
        average_vns_makespan += vns_fo.makespan;
        vns_feasible_runs += vns_fo.feasible;
        vns_best_makespan = min(vns_best_makespan, vns_fo.makespan);
        vns_worst_makespan = max(vns_worst_makespan, vns_fo.makespan);
    }

    average_vns_makespan /= N_RUNS;
    average_vns_duration /= N_RUNS;
    vector<string> vns_values = {
        instance_name,
        "VNS",
        to_string(N_RUNS),
        to_string(vns_feasible_runs),
        to_string(vns_best_makespan),
        to_string(average_vns_makespan),
        to_string(vns_worst_makespan),
        to_string(average_vns_duration)
    };

    return vns_values;
}

vector<string> runAlnsBenchamark(
    const string& instance_name,
    Graph& graph,
    const Instance& instance,
    mt19937& gen,
    Timer& timer
){
    ALNSParams alns_params;    

    int alns_feasible_runs = 0;
    double average_alns_makespan = 0.0;
    double alns_best_makespan = numeric_limits<double>::max();
    double alns_worst_makespan = numeric_limits<double>::min();
    double average_alns_duration = 0.0;

    for(int i = 0; i < N_RUNS; ++i){
        double alns_begin = timer.getElapsed();
        auto [alns_fo, alns_sol] = solveMT_ALNS(
            alns_params, 
            graph, 
            instance, 
            NULL, 
            gen, 
            false
        );
        double alns_end = timer.getElapsed();

        average_alns_duration += alns_end - alns_begin;
        average_alns_makespan += alns_fo.makespan;
        alns_feasible_runs += alns_fo.feasible;
        alns_best_makespan = min(alns_best_makespan, alns_fo.makespan);
        alns_worst_makespan = max(alns_worst_makespan, alns_fo.makespan);
    }
    
    average_alns_duration /= N_RUNS;
    average_alns_makespan /= N_RUNS;
    vector<string> alns_values = {
        instance_name,
        "ALNS",
        to_string(N_RUNS),
        to_string(alns_feasible_runs),
        to_string(alns_best_makespan),
        to_string(average_alns_makespan),
        to_string(alns_worst_makespan),
        to_string(average_alns_duration)
    };

    return alns_values;
}