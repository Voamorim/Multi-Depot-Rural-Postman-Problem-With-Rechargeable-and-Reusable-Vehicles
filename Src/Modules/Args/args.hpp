#ifndef ARGS_HPP
#define ARGS_HPP

#include <string>
#include <iostream>
#include <cstring>

using namespace std;

#define INSTANCES_PATH "../Instances/ParsedInstances/Instances/"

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
        tuple<string, char> getInputFile(const int& argc, char **argv);
        int getSolutionMethod(const int& argc, char **argv);
        bool getVerboseFlag(const int &argc, char **argv);
        bool getFactorialTestFlag(const int &argc, char **argv);
};

#endif