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
#include "paths.hpp"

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
    filesystem::path input_file_path; 
    char instance_set;
    int instance_id;
    tie(input_file_path, instance_set, instance_id) = Args().getInputFile(argc, argv);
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
                factorialTestMT_VNS(graph, instance, instance_set, instance_id, gen, verbose);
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
                factorialTestMT_ALNS(graph, instance, instance_set, instance_id, gen, verbose);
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
