#include "args.hpp"
#include "paths.hpp"
#include "instance.hpp"
#include "graph.hpp"
#include "mt.hpp"
#include "vns.hpp"
#include "alns.hpp"
#include "benchmark.hpp"

#include <algorithm>
#include <string>
#include <fstream>
#include <filesystem>

using namespace std;

int main(int argc, char** argv){
    random_device rd;
    mt19937 gen(rd());

    // Faz o parsing do argc argv
    RunConfig config = Args::parseArgs(argc, argv);

    if (config.method == ALL and config.mode == BENCHMARK_MODE) {
        fullBenchmark(config.instance_set, gen, config.verbose);
        return 0;
    }
    
    if(config.verbose){
        cout << "[INFO] Caminho da instancia selecionada: " << config.instance_path << endl << endl;
    }

    // Le a instancia 
    ifstream instance_file(config.instance_path);
    if(!instance_file.is_open()){
        cerr << "[ERRO] Nao foi possivel de abrir o arquivo de entrada da instancia." << endl;
        exit(EXIT_FAILURE);
    }
    Instance instance = readInstance(instance_file, config.instance_set);
    instance_file.close();

    // Imprime os parametros da instancia 
    if(config.verbose){
        debugInstance(instance);
    }

    // Constroi o grafo e calcula as distancias minimas de todos para todos
    Graph graph = Graph();
    graph.buildGraph(instance);
    graph.calcDistMatrix();

    VNSParams vns_params;
    ALNSParams alns_params;

    switch (config.method){
        
        case MT_HEURISTIC:

            // Benchmark
            if(config.mode == BENCHMARK_MODE){
                
                if(config.verbose) {
                    cout << "[INFO] Opcao Benchmark para a Heuristica MT selecionada!" << endl << endl;
                }

                mtBenchmark(
                    config.instance_set,
                    config.verbose
                );

            } else 
           
            // Solucao padrao
            {

                if(config.verbose){
                    cout << "[INFO] Opcao Heuristica MT selecionada!" << endl << endl;
                }

                solveMT(
                    graph, 
                    instance, 
                    config.verbose
                );
                
            }   

            break;

        case VNS_METAHEURISTIC:

            // Teste fatorial
            if(config.mode == FACTORIAL_MODE){

                if(config.verbose){
                    cout << "[INFO] Opcao Teste Fatorial para a Metaheuristica MT+VNS selecionada!" << endl << endl;
                }

                factorialTestMT_VNS(
                    graph, 
                    instance, 
                    config.instance_set, 
                    config.instance_id, 
                    gen, 
                    config.verbose
                );

            } else 
           
            // Evolucao
            if (config.mode == EVOLUTION_MODE) {

                if(config.verbose){
                    cout << "[INFO] Opcao Evolucao da Metaheuristica MT+VNS selecionada!" << endl << endl;
                }

                evolutionMT_VNS(
                    vns_params, 
                    graph, 
                    instance, 
                    config.instance_set, 
                    config.instance_id, 
                    gen, 
                    config.verbose
                );

            } else 

            // Benchmark
            if (config.mode == BENCHMARK_MODE) {
                
                if(config.verbose){
                    cout << "[INFO] Opcao Benchmark para a Metaheuristica MT+VNS selecionada!" << endl << endl;
                }

                vnsBenchmark(
                    config.instance_set,
                    gen,
                    config.verbose
                );

            }

            // Solucao padrao
            {

                if(config.verbose){
                    cout << "[INFO] Opcao Metaheuristica MT+VNS selecionada!" << endl << endl;
                }

                solveMT_VNS(
                    vns_params, 
                    graph, 
                    instance, 
                    NULL, 
                    gen, 
                    config.verbose
                );

            }

            break;

        case ALNS_METAHEURISTIC:

            // Teste fatorial
            if(config.mode == FACTORIAL_MODE){

                if(config.verbose){
                    cout << "[INFO] Opcao Teste Fatorial para a Metaheuristica MT+ALNS selecionada!" << endl << endl;
                }

                factorialTestMT_ALNS(
                    graph, 
                    instance, 
                    config.instance_set, 
                    config.instance_id, 
                    gen, 
                    config.verbose
                );

            } else 
            
            // Evolucao
            if (config.mode == EVOLUTION_MODE) {
                
                if(config.verbose){
                    cout << "[INFO] Opcao Evolucao da Metaheuristica MT+ALNS selecionada!" << endl << endl;
                }

                evolutionMT_ALNS(
                    alns_params,
                    graph,
                    instance,
                    config.instance_set,
                    config.instance_id,
                    gen, 
                    config.verbose
                );

                return 0;  
            } else 
          
            // Benchmark            
            if (config.mode == BENCHMARK_MODE) {
                
                if(config.verbose){
                    cout << "[INFO] Opcao Benchmark para a Metaheuristica MT+ALNS selecionada!" << endl << endl;
                }

                alnsBenchmark(
                    config.instance_set,
                    gen,
                    config.verbose
                );

            }

            // Solucao padrao
            {

                if(config.verbose){
                    cout << "[INFO] Opcao Metaheuristica MT+ALNS selecionada!" << endl << endl;
                }
                
                solveMT_ALNS(
                    alns_params, 
                    graph, 
                    instance,
                    NULL, 
                    gen, 
                    config.verbose
                );

            }

            break;

        case ALL:
            
            // Teste fatorial
            if(config.mode == FACTORIAL_MODE){
                
                if(config.verbose){
                    cout << "[INFO] Opcao Teste Fatorial para ambas as Metaheuristicas selecionada!" << endl << endl;
                }

                factorialTestMT_VNS(
                    graph, 
                    instance, 
                    config.instance_set, 
                    config.instance_id, 
                    gen, 
                    config.verbose
                );

                factorialTestMT_ALNS(
                    graph, 
                    instance, 
                    config.instance_set, 
                    config.instance_id, 
                    gen, 
                    config.verbose
                );

            } else 
           
            // Evolucao
            if (config.mode == EVOLUTION_MODE) {
                
                if(config.verbose){
                    cout << "[INFO] Opcao Evolucao de ambas Metaheuristicas selecionada!" << endl << endl;
                }
                
                evolutionMT_VNS(
                    vns_params, 
                    graph, 
                    instance, 
                    config.instance_set, 
                    config.instance_id, 
                    gen, 
                    config.verbose
                );

                evolutionMT_ALNS(
                    alns_params,
                    graph,
                    instance,
                    config.instance_set,
                    config.instance_id,
                    gen,
                    config.verbose
                );
            } else 

            // Solucao pardrao
            {
                
                if(config.verbose){
                    cout << "[INFO] Opcao Solucao Padrao de ambas Metaheuristicas selecionada!" << endl << endl;
                }
                
                solveMT_VNS(
                    vns_params, 
                    graph, 
                    instance, 
                    NULL, 
                    gen, 
                    config.verbose
                );
                
                solveMT_ALNS(
                    alns_params, 
                    graph, 
                    instance,
                    NULL, 
                    gen, 
                    config.verbose
                );

            }
    }
    return 0;
}