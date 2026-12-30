#include "solve_mt.hpp"

tuple<FO, vector<vector<vector<int>>>> solveMT(
    Graph& graph, 
    const Instance &instance, 
    const bool verbose
){
    string label = "Heuristica MT para o problema MD-RPP-RRV";
    Timer timer(label, not verbose);

    if(verbose){
        cout << "Aplicando a Heuristica MT para o problema MD-RPP-RRV..." << endl << endl;
    }

    // Aplica a heuristica MT
    auto [mt_fo, mt_solution] = MT(graph, instance);

    return make_tuple(mt_fo, mt_solution);
}
