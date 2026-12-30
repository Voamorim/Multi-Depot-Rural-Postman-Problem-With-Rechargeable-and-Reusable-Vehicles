#include "solve_vns.hpp"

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