#include "args.hpp"

int Args::getId(const int argc, char** argv, const string& flag, const string& full_flag){
    for(int i = 1; i + 1 < argc; ++i){
        if(not strcmp(argv[i], flag.c_str()) or not strcmp(argv[i], full_flag.c_str())){
            return atoi(argv[i+1]);
        }
    }
    return 1;
}

int Args::getInstanceId(const int argc, char **argv){
    string instance_id_flag = "-i";
    string full_instance_id_flag = "--id";
    return getId(argc, argv, instance_id_flag, full_instance_id_flag);
}

char Args::getInstancesSet(const int argc, char **argv){
    string instance_set_flag = "-s";
    string full_instance_set_flag = "-set";

    for(int i = 1; i + 1 < argc; ++i){
        if(not strcmp(argv[i], instance_set_flag.c_str()) or not strcmp(argv[i], full_instance_set_flag.c_str())){
            return argv[i+1][0];
        }
    }
    return 'A';
}

tuple<string, char> Args::getInputFile(const int& argc, char **argv){
    int instance_id = getInstanceId(argc, argv);
    char instance_set = getInstancesSet(argc, argv);

    string dir_path = "Set"s + instance_set + "/"s;
    string file_name = dir_path + instance_set + to_string(instance_id) + ".txt"s;

    string instance_path = INSTANCES_PATH + file_name;
    return make_tuple(instance_path, instance_set);
}

int Args::getSolutionMethod(const int &argc, char** argv){
    string method_flag = "-m";
    string full_method_flag = "--method";

    for(int i = 1; i + 1 < argc; ++i){
        if(not strcmp(argv[i], method_flag.c_str()) or not strcmp(argv[i], full_method_flag.c_str())){
            string method = argv[i+1];

            if(method == "mt" or method == "MT") return MT_HEURISTIC;
            if(method == "vns" or method == "VNS") return VNS_METAHEURISTIC;
            if(method == "alns" or method == "ALNS") return ALNS_METAHEURISTIC;
            if(method == "all" or method == "ALL") return ALL;

            cerr << "[args.cpp] ERRO: O metodo " << method << " nao foi implementado. Use \"MT\", \"VNS\", \"ALNS\" ou \"ALL\"" << endl;
            exit(1);
        }
    }
    return VNS_METAHEURISTIC; // executa o vns por padrao
}

bool Args::getVerboseFlag(const int &argc, char **argv){
    string verbose_flag = "-v";
    string full_verbose_flag = "--verbose";

    for(int i = 1; i < argc; i++){
        if(not strcmp(argv[i], verbose_flag.c_str()) or not strcmp(argv[i], full_verbose_flag.c_str())){
            return true;
        }
    }
    return false;
}

bool Args::getFactorialTestFlag(const int &argc, char **argv){
    string verbose_flag = "-f";
    string full_verbose_flag = "--factorial-test";

    for(int i = 1; i < argc; i++){
        if(not strcmp(argv[i], verbose_flag.c_str()) or not strcmp(argv[i], full_verbose_flag.c_str())){
            return true;
        }
    }
    return false;
}