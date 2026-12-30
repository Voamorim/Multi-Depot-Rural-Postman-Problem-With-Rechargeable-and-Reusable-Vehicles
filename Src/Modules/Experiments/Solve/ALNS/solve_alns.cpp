#include "solve_alns.hpp"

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