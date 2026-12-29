#ifndef ALNS_HPP
#define ALNS_HPP

#include <chrono>
#include <cmath>
#include <filesystem>
#include <utility>

#include "build_csv.hpp"
#include "graph.hpp"
#include "md_rpp_rrv.hpp"
#include "instance.hpp"
#include "intra_route_neighborhood_operators.hpp"
#include "evaluate.hpp"
#include "timer.hpp"
#include "mt.hpp"
#include "paths.hpp"

using namespace std;

struct ALNSParams {
    int Iterations = 25;
    double Alpha = 0.95;
    double ReactionFactor = 0.10;

    double InitialTemp = 500.0;
    double MinTemp = 0.05;
};

struct AdaptiveRoulette {
    vector<double> weights;
    vector<double> scores;
    vector<int> uses;

    explicit AdaptiveRoulette(int num_operators, double initial_weight = 1.0);

    int select(mt19937& gen) const;
    void recordUse(int op_idx, double reward);
    void updateWeights(double reaction_factor, double min_weight = 0.05);
};

tuple<FO, Solution2D> solveMT_ALNS(
    const ALNSParams& parameters,
    Graph &graph, 
    const Instance &instance, 
    CsvBuilder* evolution_csv,
    mt19937& gen, 
    const bool verbose
);

void evolutionMT_ALNS(
    const ALNSParams &parameters,
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
);

void factorialTestMT_ALNS(
    Graph& graph,
    const Instance& instance,
    const char instance_set,
    const int instance_id,
    mt19937& gen,
    const bool verbose
);

Solution2D alns(
    Solution2D solution_2d, 
    const ALNSParams& parameters,
    Graph& graph, 
    CsvBuilder* evolution_csv,
    const Instance& instance, 
    mt19937& gen
);

// Remove q arestas obrigatórias relacionadas entre si (Shaw Removal) da Solution2D
// e retorna o vetor com os nós (REQ_EDGE) removidos
vector<Node> shawRemoval(
    Solution2D& solution,
    Graph& graph,
    const Instance& instance,
    mt19937& gen,
    int q,
    double p = 6.0
);

// Remove iterativamente q arestas obrigatórias de maior custo marginal (Worst Removal)
// da Solution2D e retorna o vetor com os nós (REQ_EDGE) removidos
vector<Node> worstRemoval(
    Solution2D& solution,
    Graph& graph,
    const Instance& instance,
    mt19937& gen,
    int q,
    double p = 3.0
);

// Remove q arestas obrigatórias escolhidas uniformemente ao acaso (Random Removal)
// da Solution2D e retorna o vetor com os nós (REQ_EDGE) removidos
vector<Node> randomRemoval(
    Solution2D& solution,
    mt19937& gen,
    int q
);
// Reinsere gulosamente as arestas obrigatórias removidas na Solution2D parcial,
// minimizando penalidades de bateria, o makespan e o incremento de tempo (incluindo recargas)
Solution2D greedyInsertion(
    Solution2D solution,
    const vector<Node>& removed,
    Graph& graph,
    const Instance& instance
);

// Reinsere as arestas obrigatórias removidas usando a heurística Regret-k (padrão Regret-2),
// priorizando arestas que mais sofreriam aumento de custo caso percam sua melhor opção de rota
Solution2D regretInsertion(
    Solution2D solution,
    const vector<Node>& removed,
    Graph& graph,
    const Instance& instance,
    int k_regret = 2
);

//[TODO]: simulated Annealing para validar se vamos aceitar ou não a solução


#endif

