#include <iostream>
#include <vector>
#include <string>
#include <chrono>
#include <random>
#include <cuda_runtime_api.h>
#include "Avx2/Brute_force_avx2.h"
#include "Seq/Brute_Force_seq.h"
#include "Seq/MD5_seq.h"
#include "Avx2/MD5_avx2.h"
#include "Pararrell/brute_force_Parrarell.h"
#include "GPU/brute_force_gpu.cuh"

using namespace std;
using namespace std::chrono;

constexpr int max_len = 8;
constexpr int iterations = 3;

int main() {
    constexpr int pwd_length = max_len;

    random_device rd;
    mt19937 gen(rd());
    extern const string full_charset;
    uniform_int_distribution<> dist(0, full_charset.size() - 1);

    const unsigned n_threads = thread::hardware_concurrency();

    double sum_seq     = 0.0;
    double sum_avx2    = 0.0;
    double sum_par     = 0.0;
    double sum_par_seq = 0.0;
    double sum_gpu     = 0.0;
    double sum_gpu_fast= 0.0;

    // zmienne do przygotowania gpu- ten narzut poczatkowy nie jest doliczany do wynikow
    size_t warm_len = 1;
    uint8_t dummy_hash[16] = {};
    char dummy_guess[32] = {};

    //  wersja 1
    cudaDeviceReset();
    auto start_cold = high_resolution_clock::now();
    brute_force_gpu(&warm_len, dummy_hash, dummy_guess, full_charset, false);
    auto end_cold = high_resolution_clock::now();
    duration<double> time_gpu_cold_start = end_cold - start_cold;
    cout << "Jednorazowy narzut startowy GPU wersja 1: "
         << time_gpu_cold_start.count() << " s\n\n";

    //  wersja 2
    cudaDeviceReset();
    auto start_cold_fast = high_resolution_clock::now();
    brute_force_gpu(&warm_len, dummy_hash, dummy_guess, full_charset, true);
    auto end_cold_fast = high_resolution_clock::now();
    duration<double> time_gpu_cold_start_fast = end_cold_fast - start_cold_fast;
    cout << "Jednorazowy narzut startowy GPU wersja 2: "
         << time_gpu_cold_start_fast.count() << " s\n\n";

    // dolozenie przygotowania gpu tez pod 1 wersje, bo byla usuwana do pomiarow
    brute_force_gpu(&warm_len, dummy_hash, dummy_guess, full_charset, false);

    for (int iter = 1; iter <= iterations; ++iter) {

        cout << "\n================ Iteracja " << iter << "/" << iterations << " ================\n";

        // cout << "Podaj haslo (max dlugosc: " << pwd_length << "): ";
        // cin >> secret_password;

        string secret_password = "";
        for (int i = 0; i < pwd_length; ++i) {
            secret_password += full_charset[dist(gen)];
        }
        cout << "Wygenerowane haslo: " << secret_password << "\n\n";

        uint8_t target_hash[16];
        md5(reinterpret_cast<const uint8_t*>(secret_password.c_str()), secret_password.length(), target_hash);

        /*
         *cout << "--- Rozpoczynam lamanie hasla (Sekwencyjne) ---" << endl;
        auto start_seq = high_resolution_clock::now();

        char guess_seq[32] = {};
        bool found_seq = false;

        for (int len = 1; len <= max_len; ++len) {
            if (brute_force_seq(guess_seq, 0, len, target_hash)) {
                guess_seq[len] = '\0';
                found_seq = true;
                break;
            }
        }

        auto end_seq = high_resolution_clock::now();
        duration<double> time_seq = end_seq - start_seq;

        if (found_seq) {
            cout << "Zlamano haslo: " << guess_seq << endl;
        } else {
            cout << "Nie znaleziono hasla." << endl;
        }
        cout << "Czas dzialania (Seq): " << time_seq.count() << " sekund.\n\n";


        cout << "Rozpoczynam lamanie hasla (AVX2)" << endl;
        auto start_avx2 = high_resolution_clock::now();

        char guess_avx2[32] = {};
        bool found_avx2 = false;

        for (size_t len = 1; len <= max_len; ++len) {
            if (brute_force_avx2(&len, target_hash, guess_avx2)) {
                found_avx2 = true;
                break;
            }
        }


        auto end_avx2 = high_resolution_clock::now();
        duration<double> time_avx2 = end_avx2 - start_avx2;

        if (found_avx2) {
            cout << "Zlamano haslo: " << guess_avx2 << endl;
        } else {
            cout << "Nie znaleziono hasla." << endl;
        }
        cout << "Czas dzialania (AVX2): " << time_avx2.count() << " sekund.\n\n";


        cout << "Rozpoczynam lamanie hasla (Wspolbieznie: watki + AVX2)" << endl;
        cout << "Liczba watkow: " << (n_threads ? n_threads : 4) << endl;
        auto start_par = high_resolution_clock::now();

        char guess_par[32] = {};
        bool found_par = false;

        for (size_t len = 1; len <= max_len; ++len) {
            if (brute_force_parallel(&len, target_hash, guess_par)) {
                found_par = true;
                break;
            }
        }

        auto end_par = high_resolution_clock::now();
        duration<double> time_par = end_par - start_par;

        if (found_par) {
            cout << "Zlamano haslo: " << guess_par << endl;
        } else {
            cout << "Nie znaleziono hasla." << endl;
        }
        cout << "Czas dzialania (Parallel + AVX2): " << time_par.count() << " sekund.\n\n";


        cout << "Rozpoczynam lamanie hasla (Wspolbieznie bez AVX: tylko watki)" << endl;
        auto start_par_seq = high_resolution_clock::now();

        char guess_par_seq[32] = {};
        bool found_par_seq = false;

        for (size_t len = 1; len <= max_len; ++len) {
            if (brute_force_parallel_seq(&len, target_hash, guess_par_seq)) {
                found_par_seq = true;
                break;
            }
        }

        auto end_par_seq = high_resolution_clock::now();
        duration<double> time_par_seq = end_par_seq - start_par_seq;

        if (found_par_seq) {
            cout << "Zlamano haslo: " << guess_par_seq << endl;
        } else {
            cout << "Nie znaleziono hasla." << endl;
        }
        cout << "Czas dzialania (Parallel bez AVX): " << time_par_seq.count() << " sekund.\n\n";

*/
        // wersja 1 GPU
        auto start_gpu = high_resolution_clock::now();
        char guess_gpu[32] = {};
        bool found_gpu = false;

        for (size_t len = 1; len <= max_len; ++len) {
            if (brute_force_gpu(&len, target_hash, guess_gpu, full_charset, false)) {
                found_gpu = true;
                break;
            }
        }
        auto end_gpu = high_resolution_clock::now();
        duration<double> time_gpu = end_gpu - start_gpu;

        if (found_gpu) {
            cout << "Zlamano haslo: " << guess_gpu << endl;
        } else {
            cout << "Nie znaleziono hasla." << endl;
        }
        cout << "Czas dzialania (GPU) dla wersji 1: " << time_gpu.count() << " sekund.\n\n";

        // wersja 2 GPU
        auto start_gpu_fast = high_resolution_clock::now();
        found_gpu = false;

        for (size_t len = 1; len <= max_len; ++len) {
            if (brute_force_gpu(&len, target_hash, guess_gpu, full_charset, true)) {
                found_gpu = true;
                break;
            }
        }
        auto end_gpu_fast = high_resolution_clock::now();
        duration<double> time_gpu_fast = end_gpu_fast - start_gpu_fast;

        if (found_gpu) {
            cout << "Zlamano haslo: " << guess_gpu << endl;
        } else {
            cout << "Nie znaleziono hasla." << endl;
        }
        cout << "Czas dzialania (GPU) dla wersji 2: " << time_gpu_fast.count() << " sekund.\n\n";

        /*
         cout << "Czas Sekwencyjny:       " << time_seq.count() << " s" << endl;
        cout << "Czas AVX2:              " << time_avx2.count() << " s" << endl;
        cout << "Czas Parallel (watki):  " << time_par_seq.count() << " s" << endl;
        cout << "Czas Parallel + AVX2:   " << time_par.count() << " s" << endl;
        cout << "Czas gpu wersja1        " << time_gpu.count() << " s" << endl;
        cout << "Czas gpu wersja2        " << time_gpu_fast.count() << " s" << endl;

        if (time_avx2.count() > 0) {
            cout << "Przyspieszenie AVX2:            " << time_seq.count() / time_avx2.count() << "x" << endl;
        }
        if (time_par_seq.count() > 0) {
            cout << "Przyspieszenie Parallel:        " << time_seq.count() / time_par_seq.count() << "x" << endl;
        }
        if (time_par.count() > 0) {
            cout << "Przyspieszenie Parallel + AVX2: " << time_seq.count() / time_par.count() << "x" << endl;
        }
        if (time_gpu.count() > 0) {
            cout << "Przyspieszenie GPU wersja1:     " << time_seq.count() / time_gpu.count() << "x" << endl;
        }
        if (time_gpu_fast.count() > 0) {
            cout << "Przyspieszenie GPU wersja2:     " << time_seq.count() / time_gpu_fast.count() << "x" << endl;
        }

        sum_seq     += time_seq.count();

        sum_avx2    += time_avx2.count();
        */
        //sum_par     += time_par.count();
        //sum_par_seq += time_par_seq.count();
        sum_gpu     += time_gpu.count();
        sum_gpu_fast     += time_gpu_fast.count();
    }

    const double avg_seq     = sum_seq / iterations;
    const double avg_avx2    = sum_avx2 / iterations;
    const double avg_par     = sum_par / iterations;
    const double avg_par_seq = sum_par_seq / iterations;
    const double avg_gpu     = sum_gpu / iterations;
    const double avg_gpu_fast     = sum_gpu_fast / iterations;

    cout << "\n================ Srednie z " << iterations << " iteracji (dlugosc hasla: " << max_len << ") ================\n";
    cout << "Sredni czas Sekwencyjny:       " << avg_seq << " s" << endl;
    cout << "Sredni czas AVX2:              " << avg_avx2 << " s" << endl;
    cout << "Sredni czas Parallel (watki):  " << avg_par_seq << " s" << endl;
    cout << "Sredni czas Parallel + AVX2:   " << avg_par << " s" << endl;
    cout << "Sredni czas gpu wersja1:       " << avg_gpu << " s" << endl;
    cout << "Sredni czas gpu wersja2:       " << avg_gpu_fast << " s" << endl;

    if (avg_avx2 > 0) {
        cout << "Srednie przyspieszenie AVX2:            " << avg_seq / avg_avx2 << "x" << endl;
    }
    if (avg_par_seq > 0) {
        cout << "Srednie przyspieszenie Parallel:        " << avg_seq / avg_par_seq << "x" << endl;
    }
    if (avg_par > 0) {
        cout << "Srednie przyspieszenie Parallel + AVX2: " << avg_seq / avg_par << "x" << endl;
    }
    if (avg_gpu > 0) {
        cout << "Srednie przyspieszenie GPU wersja1:     " << avg_seq / avg_gpu << "x" << endl;
        cout << "Przy czym narzut startowy GPU to:       " << time_gpu_cold_start.count() << " s\n\n";
    }
    if (avg_gpu_fast > 0) {
        cout << "Srednie przyspieszenie GPU wersja2:     " << avg_seq / avg_gpu_fast << "x" << endl;
        cout << "Przy czym narzut startowy GPU to:       " << time_gpu_cold_start_fast.count() << " s\n\n";
    }

    return 0;
}