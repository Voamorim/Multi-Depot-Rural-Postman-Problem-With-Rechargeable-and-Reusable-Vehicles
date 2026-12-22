#ifndef ARGS_HPP
#define ARGS_HPP

#include "paths.hpp"

#include <string>
#include <iostream>
#include <cstring>
#include <filesystem>

using namespace std;

enum SolutionMethod {
    MT_HEURISTIC = 1,
    VNS_METAHEURISTIC = 2,
    ALNS_METAHEURISTIC = 3,
    ALL = 4
};

class Args {
    private:
        int getId(const int argc, char** argv, const string& flag, const string& full_flag);
        int getInstanceId(const int argc, char **argv) ;
        char getInstancesSet(const int argc, char **argv);
    public:
        tuple<filesystem::path, char, int> getInputFile(const int& argc, char **argv);
        int getSolutionMethod(const int& argc, char **argv);
        bool getVerboseFlag(const int &argc, char **argv);
        bool getFactorialTestFlag(const int &argc, char **argv);
};

#endif