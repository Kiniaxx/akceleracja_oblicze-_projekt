#include <cstdio>
#include <cstring>
#include <cstdint>
#include <string>
#include <chrono>
#include <thread>
#include <fstream>

#include "Consts.h"
#include "Pararrell/brute_force_Parrarell.h"

using namespace std;
using namespace std::chrono;

int main() {
    const size_t L = 4;
    uint8_t impossible_target[16];
    memset(impossible_target, 0xFF, 16);

    unsigned max_threads = thread::hardware_concurrency();
    if (max_threads == 0) max_threads = 4;

    uint64_t total = 1;
    for (size_t i = 0; i < L; ++i) total *= full_charset.size();

    printf("Wykryta liczba watkow sprzetowych: %u\n", max_threads);

    ofstream csv("benchmark.csv");
    csv << "num_threads,time_par_avx2_s,time_par_seq_s\n";

    printf("%-8s %-20s %-20s\n", "Watki", "Parallel+AVX2 [s]", "Parallel bez AVX [s]");

    double best_time = 1e18;
    unsigned best_threads = 1;

    for (unsigned t = 1; t <= max_threads; ++t) {

        char guess_par[64] = {};
        auto start_par = high_resolution_clock::now();
        brute_force_parallel(&L, impossible_target, guess_par, t);
        auto end_par = high_resolution_clock::now();
        duration<double> time_par = end_par - start_par;

        char guess_par_seq[64] = {};
        auto start_par_seq = high_resolution_clock::now();
        brute_force_parallel_seq(&L, impossible_target, guess_par_seq, t);
        auto end_par_seq = high_resolution_clock::now();
        duration<double> time_par_seq = end_par_seq - start_par_seq;

        printf("%-8u %-20.6f %-20.6f\n", t, time_par.count(), time_par_seq.count());
        csv << t << "," << time_par.count() << "," << time_par_seq.count() << "\n";

        if (time_par.count() < best_time) {
            best_time = time_par.count();
            best_threads = t;
        }
    }
    csv.close();

    printf("\nZapisano wyniki do benchmark.csv\n");
    printf("Najlepszy czas (Parallel+AVX2): %.6f s przy %u watkach\n", best_time, best_threads);

    return 0;
}