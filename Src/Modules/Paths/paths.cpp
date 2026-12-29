#include "paths.hpp"

namespace Paths {
    const fs::path ROOT = "..";

    // Instâncias
    const fs::path PARSED_INSTANCES_DIR = ROOT / "Instances" / "ParsedInstances" / "Instances";
    const fs::path SET_A_DIR = PARSED_INSTANCES_DIR / "SetA";
    const fs::path SET_B_DIR = PARSED_INSTANCES_DIR / "SetB";
    const fs::path SET_C_DIR = PARSED_INSTANCES_DIR / "SetC";

    // Resultados
    const fs::path RESULTS_DIR = ROOT / "Results";
    const fs::path BENCHMARK_DIR = RESULTS_DIR / "Benchmark";
    const fs::path FACTORIAL_DIR = RESULTS_DIR / "FactorialTests";
    const fs::path EVOLUTION_DIR = RESULTS_DIR / "Evolution";

    fs::path getUniqueName(
        const fs::path& folder_path, 
        const string& file_name
    ){
        fs::path final_path = folder_path / file_name;
        
        if(not fs::exists(final_path)){
            return final_path;
        }

        string base_name = final_path.stem().string();
        string extension = final_path.extension().string();

        int i = 1;

        while(fs::exists(final_path)){
            string new_name = base_name + "_" + to_string(i) + extension;
            final_path = folder_path / new_name;
            i++;
        }

        return final_path.string();
    }

    fs::path getInstanceSetDirPath(
        const char set
    ){
        if(set == 'A'){
            return SET_A_DIR;
        } else if (set == 'B'){
            return SET_B_DIR;
        } 
        return SET_C_DIR;
    }

    fs::path getInstanceFile(
        const char set, 
        const int instance_id
    ){
        string file_name = set + to_string(instance_id) + ".txt"s;
        string set_dir_name = "Set"s + set;

        return PARSED_INSTANCES_DIR / set_dir_name / file_name;
    }

    vector<fs::path> getAllInstances(
        fs::path instance_set_path
    ){
        vector<fs::path> instances;
        for(const auto& instance : fs::directory_iterator(instance_set_path)){
            if(not instance.is_regular_file())
                continue;
            
            instances.push_back(instance);
        }
        return instances;
    }

    fs::path getBenchmarkCsv(
        const char set, 
        const int method,
        bool unique
    ){
        string filename = "benchmark_set"s + set + ".csv"s;

        string set_dir_name = "Set"s + set;

        string method_dir;
        switch (method){
            case MT_HEURISTIC:
                method_dir = "MT";
                break;
            case VNS_METAHEURISTIC:
                method_dir = "VNS";
                break;
            case ALNS_METAHEURISTIC:
                method_dir = "ALNS";
                break;
            case ALL:
                method_dir = "ALL";
                break;
        }

        fs::path bench_set_dir = BENCHMARK_DIR / method_dir / set_dir_name;
        fs::create_directories(bench_set_dir);

        if(unique){
            return getUniqueName(bench_set_dir, filename);
        }
        return bench_set_dir / filename;
    }

    fs::path getFactorialCsv(
        const char set, 
        const int instance_id, 
        const int method,
        bool unique
    ){
        string filename = "factorial_"s + set + to_string(instance_id) + ".csv"s;

        string metaheuristic = method == VNS_METAHEURISTIC ? "VNS" : "ALNS";
        string set_dir_name = "Set"s + set;
        fs::path fac_dir = FACTORIAL_DIR / metaheuristic / set_dir_name;

        fs::create_directories(fac_dir);

        if(unique){
            return getUniqueName(fac_dir, filename);
        }
        return fac_dir / filename;
    }

    fs::path getEvolutionCsv(
        const char set,
        const int instance_id,
        const int method,
        bool unique 
    ){
        string filename = "evolution_"s + set + to_string(instance_id) + ".csv"s;

        string metaheuristic = method == VNS_METAHEURISTIC ? "VNS" : "ALNS";
        string set_dir_name = "Set"s + set;
        string instance_name = set + to_string(instance_id);
        fs::path evo_dir = EVOLUTION_DIR / set_dir_name / metaheuristic / instance_name;

        fs::create_directories(evo_dir);

        if(unique){
            return getUniqueName(evo_dir, filename);
        }
        return evo_dir / filename;
    }
}