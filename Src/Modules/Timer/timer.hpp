#ifndef TIMER_HPP
#define TIMER_HPP

#include <chrono>
#include <iostream>
#include <string>

using namespace std;

class Timer {
    public:
        void stop();
        void elapsed();
        double getElapsed();
        chrono::duration<double, milli> now();

        Timer(string _name, bool _silent);
        ~Timer();

    private:
        string name;
        bool running;
        bool silent;
        chrono::steady_clock::time_point start;
};

#endif