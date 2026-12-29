#include "args.hpp"

inline bool equalsFlag(const char *arg, const string short_flag, const string long_flag);
int parseMethod(string& method);
int parseMode(string& mode);

void validateConfig(const RunConfig& config);

RunConfig Args::parseArgs(const int argc, char** argv){
    RunConfig config;

    for(int i = 1; i < argc; ++i){
        const char* arg = argv[i];

        // Help (-h|--help)
        if(equalsFlag(arg, HELP_SHORT_FLAG, HELP_LONG_FLAG)){
            printHelp();
            exit(0);
        } else 

        // Verbose (-v|--verbose)
        if(equalsFlag(arg, VERBOSE_SHORT_FLAG, VERBOSE_LONG_FLAG)){
            config.verbose = true;
        } else 

        // Instance Set (-s|--set)
        if(equalsFlag(arg, INSTANCE_SET_SHORT_FLAG, INSTANCE_SET_LONG_FLAG)){
            if(i + 1 >= argc){
                cerr << "[ERRO] " << arg << " exige que um valor seja passado (A|B|C)." << endl;
                exit(EXIT_FAILURE);
            }

            config.instance_set = toupper(argv[++i][0]);
        } else 

        // Instance Id (-i|--id)
        if(equalsFlag(arg, INSTANCE_ID_SHORT_FLAG, INSTANCE_ID_LONG_FLAG)){
            if(i + 1 >= argc){
                cerr << "[ERRO] " << arg << " exige que o id da instancia seja especificado." << endl;
                exit(EXIT_FAILURE);
            }

            config.instance_id = strtol(argv[++i], NULL, 10);
        } else 

        // Method (-m|--method)
        if(equalsFlag(arg, METHOD_SHORT_FLAG, METHOD_LONG_FLAG)){
            if(i + 1 >= argc){
                cerr << "[ERRO] " << arg << " exige que o metodo de solucao seja especificado "; 
                cerr << "(MT|VNS|ALNS|ALL)." << endl;
                exit(EXIT_FAILURE);
            }

            string method = argv[++i];
            config.method = parseMethod(method);
        } else 

        // Mode (-o|--mode)
        if(equalsFlag(arg, MODE_SHORT_FLAG, MODE_LONG_FLAG)){
            if(i + 1 >= argc){
                cerr << "[ERRO]" << arg << " exige que o modo de execucao seja especificado ";
                cerr << "(Default|Factorial|Evolution|Benchmark)." << endl;
                exit(EXIT_FAILURE);
            }
            
            string mode = argv[++i];
            config.mode = parseMode(mode);
        } else 
        
        // Invalida
        {
            cerr << "[ERRO] Flag desconhecida \'" << arg << "\'. Use \'" << HELP_SHORT_FLAG << "\' ou ";
            cerr << "\'" << HELP_LONG_FLAG << "\' para ver as flags validas." << endl;
            exit(EXIT_FAILURE);
        }

    }
   
    validateConfig(config);

    config.instance_path = Paths::getInstanceFile(
        config.instance_set, 
        config.instance_id
    );
    return config;
}

void Args::printHelp(){
    cout << "Aplica Heuristicas e Metaheuristicas ao Problema do Carteiro Rural com "; 
    cout << "Multiplos Depositos e Veiculos Recarregaveis" << endl;

    // Execucao
    cout << "Uso:" << endl;
    cout << "\tmake run ARGS=\"[flags]\"" << endl;

    // Flags
    cout << "Flags:" << endl;

    cout << "\t" << INSTANCE_SET_SHORT_FLAG << ", " << INSTANCE_SET_LONG_FLAG;
    cout << "<A|B|C>                                    Conjunto de instancias (padrao: A)" << endl;

    cout << "\t" << INSTANCE_ID_SHORT_FLAG << ", " << INSTANCE_SET_LONG_FLAG;
    cout << "<id>                                       ID da instancia (padrao: 1)" << endl;
    
    cout << "\t" << METHOD_SHORT_FLAG << ", " << METHOD_LONG_FLAG;
    cout << "<MT|VNS|ALNS|ALL>                          Algoritmo a ser executado (padrao: VNS)" << endl;

    cout << "\t" << MODE_SHORT_FLAG << ", " << MODE_LONG_FLAG;
    cout << "<default|factorial|evolution|benchmark>    Modo de execucao (padrao: default)" << endl;

    cout << "\t" << VERBOSE_SHORT_FLAG << ", " << VERBOSE_LONG_FLAG;
    cout << "                                           Imprime informacoes de execucao no terminal" << endl;

    cout << "\t" << HELP_SHORT_FLAG << ", " << HELP_LONG_FLAG;
    cout << "                                           Exibe esta mensagem de ajuda" << endl;

    // TODO: colocar exemplos?

    return;
}

void validateConfig(const RunConfig& config){

    // Sets invalidos
    if(config.instance_set != 'A' and config.instance_set != 'B' and config.instance_set != 'C'){
        cerr << "[ERRO] O conjunto de instancias " << config.instance_set << " nao existe. ";
        cerr << "Utilize os Set's A, B ou C." << endl;
        exit(EXIT_FAILURE);
    }

    // Instancias invalidas
    if(config.instance_set == 'A' and (config.instance_id > 23 or config.instance_id < 1)){
        cerr << "[ERRO] Nao existe instancia " << config.instance_id << " para o Set ";
        cerr << config.instance_set << endl;
        exit(EXIT_FAILURE);
    }
    if(config.instance_set != 'A' and (config.instance_id > 8 or config.instance_id < 1)){
        cerr << "[ERRO] Nao existe instancia " << config.instance_id << " para o Set ";
        cerr << config.instance_set << endl;
        exit(EXIT_FAILURE);
    }

    // Instancias que nao estao funcionando
    if(config.instance_set != 'A' and (config.instance_id == 5 or config.instance_id == 7)){
        cerr << "[ERRO] A instancia " << config.instance_id << " do Set " << config.instance_set;
        cerr << " nao esta funcinoando no momento." << endl;
        exit(EXIT_FAILURE);
    }

    // Combinacoes invalidas
    if(config.method == MT_HEURISTIC and config.mode == EVOLUTION_MODE){
        cerr << "[ERRO] A heuristica MT nao pode ser executada no modo evolucao." << endl;
        exit(EXIT_FAILURE);
    }
    if(config.method == MT_HEURISTIC and config.mode == FACTORIAL_MODE){
        cerr << "[ERRO] A heuristica MT nao pode ser executada no modo teste fatorial." << endl;
        exit(EXIT_FAILURE);
    }
}

inline bool equalsFlag(const char *arg, const string short_flag, const string long_flag){
    return arg == short_flag or arg == long_flag;
}

void toUpper(string& s);

int parseMethod(string& method){
    toUpper(method);

    if(method == "MT")      return MT_HEURISTIC;
    if(method == "VNS")     return VNS_METAHEURISTIC;
    if(method == "ALNS")    return ALNS_METAHEURISTIC;
    if(method == "ALL")     return ALL;

    cerr << "[ERRO] Metodo \'" << method << "\' invalido. Use \'MT\', \'VNS\', \'ALNS\' ou \'ALL]\'." << endl;
    exit(EXIT_FAILURE);
}

int parseMode(string& mode){
    toUpper(mode);

    if(mode == "DEFAULT")   return DEFAULT_MODE;
    if(mode == "FACTORIAL") return FACTORIAL_MODE;
    if(mode == "EVOLUTION") return EVOLUTION_MODE;
    if(mode == "BENCHMARK") return BENCHMARK_MODE;

    cerr << "[ERRO] Modo \'" << mode << "\' invalido. Use \'Default\', \'Factorial\',"; 
    cerr << " \'Evolution]\' ou \'Benchmark\'." << endl;
    exit(EXIT_FAILURE);
}

void toUpper(string& s){
    for(char& c : s){
        c = (char) toupper((unsigned char) c);
    }
    return;
}