#include "graph.hpp"
#include "instance.hpp"
#include "mt.hpp"
#include "args.hpp"
#include "evaluate.hpp"
#include "timer.hpp"
#include "build_csv.hpp"
#include "vns.hpp"
#include "md_rpp_rrv.hpp"
#include "alns.hpp"
#include "build_csv.hpp"

#include <vector>
#include <set>
#include <algorithm>
#include <string>
#include <fstream>
#include <map>
#include <filesystem>

using namespace std;

void runAllInstances(char instance_set, mt19937& gen, const bool verbose);

int main(int argc, char** argv){
    random_device rd;
    mt19937 gen(rd());

    // Faz o parsing do argc argv
    string input_file_path;
    char instance_set;
    tie(input_file_path, instance_set) = Args().getInputFile(argc, argv);
    int solution_method = Args().getSolutionMethod(argc, argv);
    bool factorial_test = Args().getFactorialTestFlag(argc, argv);
    bool verbose = Args().getVerboseFlag(argc, argv);

    if (solution_method == ALL) {
        runAllInstances(instance_set, gen, verbose);
        return 0;
    }
    
    if(verbose){
        cout << "Caminho da instancia selecionada: " << input_file_path << endl << endl;
    }

    ifstream instance_file(input_file_path);
    if(!instance_file.is_open()){
        cerr << "[main.cpp] ERRO: Nao foi possivel de abrir o arquivo de entrada da instancia." << endl;
        return 1;
    }

    // Le a instancia do arquivo de entrada especificado 
    Instance instance = readInstance(instance_file, instance_set);
    instance_file.close();

    // Imprime os parametros do problema de acordo com o arquivo de entrada escolhido 
    if(verbose){
        debugInstance(instance);
    }

    // Constroi o grafo e calcula as distancias minimas de todos para todos
    Graph graph = Graph();
    graph.buildGraph(instance);
    graph.calcDistMatrix();

    VNSParams vns_params;
    ALNSParams alns_params;

    switch (solution_method){
        case MT_HEURISTIC:
            
        if(verbose){
                cout << "Opcao Heuristica MT selecionada!" << endl << endl;
            }
            solveMT(graph, instance, verbose);
            
            break;

        case VNS_METAHEURISTIC:

            if(factorial_test){
                if(verbose){
                    cout << "Opcao Teste Fatorial para a Metaheuristica MT+VNS selecionada!" << endl << endl;
                }
                factorialTestMT_VNS(graph, instance, gen, verbose);
            } else {
                if(verbose){
                    cout << "Opcao Metaheuristica MT+VNS selecionada!" << endl << endl;
                }
                solveMT_VNS(vns_params, graph, instance, gen, verbose);
            }

            break;

        case ALNS_METAHEURISTIC:

            if(factorial_test){
                if(verbose){
                    cout << "Opcao Teste Fatorial para a Metaheuristica MT+ALNS selecionada!" << endl << endl;
                }
                factorialTestMT_ALNS(graph, instance, gen, verbose);
            } else {
                if(verbose){
                    cout << "Opcao Metaheuristica MT+ALNS selecionada!" << endl << endl;
                }
                solveMT_ALNS(alns_params, graph, instance, gen, verbose);
            }

            break;
    }
    return 0;
}

vector<string> getAllInstances(const string instance_set_path);
string getUniqueName(string folder_path, string file_name);

void runAllInstances(char instance_set, mt19937& gen, const bool verbose){
    const int N_RUNS = 10;

    string instance_set_path = INSTANCES_PATH + "Set"s + instance_set + "/"s;
    vector<string> instances = getAllInstances(instance_set_path);

    // Inicializa csv
    string csv_folder_path = "../Results/Benchmark/Set"s + instance_set + "/"s;
    string csv_file_name = "benchmark_set"s + instance_set + ".csv"s;
    string csv_path = getUniqueName(csv_folder_path, csv_file_name);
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

    VNSParams vns_params;
    ALNSParams alns_params;

    string label = "Benchmark aplicado as instancias do Set "s + instance_set;
    Timer timer(label);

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
        csv_file->addLine(mt_values);

        // =-=-=-=-=-=-=-=-= VNS =-=-=-=-=-=-=-=-=-=-
        int vns_feasible_runs = 0;
        double average_vns_makespan = 0.0;
        double vns_best_makespan = numeric_limits<double>::max();
        double vns_worst_makespan = numeric_limits<double>::min();
        double average_vns_duration = 0.0;

        for(int i = 0; i < N_RUNS; ++i){
            double vns_begin = timer.getElapsed();
            auto [vns_fo, vns_sol] = solveMT_VNS(vns_params, graph, instance, gen, false);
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
        csv_file->addLine(vns_values);

        // =-=-=-=-=-=-=-=-=- ALNS ==-=-=-=-=-=-=-=-=-=-
        int alns_feasible_runs = 0;
        double average_alns_makespan = 0.0;
        double alns_best_makespan = numeric_limits<double>::max();
        double alns_worst_makespan = numeric_limits<double>::min();
        double average_alns_duration = 0.0;

        for(int i = 0; i < N_RUNS; ++i){
            double alns_begin = timer.getElapsed();
            auto [alns_fo, alns_sol] = solveMT_ALNS(alns_params, graph, instance, gen, false);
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
        csv_file->addLine(alns_values);
    }

    delete csv_file;
}

vector<string> getAllInstances(const string instance_set_path){
    // Le todas as instancias
    vector<string> instances;
    for(const auto& instance : filesystem::directory_iterator(instance_set_path)){
        if(not instance.is_regular_file()) continue;

        instances.push_back(instance.path());
    }
    return instances;
}

string getUniqueName(string folder_path, string file_name){
    filesystem::path final_path = folder_path + file_name;
    
    if(not filesystem::exists(final_path)){
        return final_path;
    }

    string base_name = final_path.stem().string();
    string extension = final_path.extension().string();

    int i = 1;

    while(filesystem::exists(final_path)){
        string new_name = base_name + "_" + to_string(i) + extension;
        final_path = folder_path + new_name;
        i++;
    }

    return final_path.string();
}