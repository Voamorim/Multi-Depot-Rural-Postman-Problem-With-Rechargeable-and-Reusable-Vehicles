#ifndef PATHS_HPP
#define PATHS_HPP

#include "args.hpp"

#include <filesystem>
#include <string>
#include <vector>

using namespace std;

namespace Paths {
    namespace fs = filesystem;

    extern const fs::path ROOT;

    // Instâncias
    extern const fs::path PARSED_INSTANCES_DIR;
    extern const fs::path SET_A_DIR;
    extern const fs::path SET_B_DIR;
    extern const fs::path SET_C_DIR;

    // Resultados
    extern const fs::path RESULTS_DIR;
    extern const fs::path BENCHMARK_DIR;
    extern const fs::path FACTORIAL_DIR;
    extern const fs::path EVOLUTION_DIR;

    fs::path getUniqueName(
        const fs::path& folder_path, 
        const string& file_name
    );

    fs::path getInstanceSetDirPath(
        const char set
    );

    fs::path getInstanceFile(
        const char set, 
        const int instance_id
    );

    vector<fs::path> getAllInstances(
        fs::path instance_set_path
    );

    fs::path getBenchmarkCsv(
        const char set, 
        const int method,
        bool unique = true
    );

    fs::path getFactorialCsv(
        const char set, 
        const int instance_id, 
        const int method,
        bool unique = true
    );

    fs::path getEvolutionCsv(
        const char set,
        const int instance_id,
        const int method,
        bool unique = true
    );
}

#endif