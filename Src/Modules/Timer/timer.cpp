#include "timer.hpp"

Timer::Timer(string _name, bool _silent) : name(_name), start(chrono::steady_clock::now()), running(true), silent(_silent) {}

Timer::~Timer() {
    if (running) {
        stop();
    }
}

double Timer::getElapsed() {
    auto now = chrono::steady_clock::now();
    chrono::duration<double, milli> duration = now - start;
    return duration.count();
}

void Timer::elapsed() {
    auto now = chrono::steady_clock::now();
    chrono::duration<double, milli> duration = now - start;
    cout << "[" << name << "] levou " << duration.count() << " milissegundos (ms) ate aqui."
         << endl;
}

void Timer::stop() {
    auto end = chrono::steady_clock::now();
    chrono::duration<double, milli> duration = end - start;

    if(not silent){
        cout << "SILENT == " << silent << endl;
        cout << "\"" << name << "\" levou " << duration.count() << " milissegundos (ms) para rodar." << endl;
    }

    running = false;
}