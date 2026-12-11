#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <cuda_runtime.h>
#include <device_launch_parameters.h>

#include "MD5_gpu.cuh"
#include "brute_force_gpu.cuh"

// do sprawdzenia czy cos sie wywaliło gdzie i dlaczego
#define CUDA_CHECK(call)                                                      \
    do {                                                                      \
        cudaError_t err = (call);                                            \
        if (err != cudaSuccess) {                                            \
        fprintf(stderr, "Blad GPU %s:%d: %s\n", __FILE__, __LINE__,      \
        cudaGetErrorString(err));                                 \
        }                                                                     \
    } while (0)

__constant__ char   d_charset_const[128];
__constant__ int    d_cs_len_const;
__constant__ int    d_pwd_len_const;
__constant__ uint8_t d_target_const[16];

__device__ int  g_found = 0;
__device__ char g_result[16];

// wersja 1
__global__ void brute_force_kernel(uint64_t total) {
    extern __shared__ char s_charset[];

    for (int i = threadIdx.x; i < d_cs_len_const; i += blockDim.x) {
        s_charset[i] = d_charset_const[i];
    }

    __syncthreads();

    const int L      = d_pwd_len_const;
    const int cs_len = d_cs_len_const;

    uint64_t idx    = blockIdx.x * (uint64_t)blockDim.x + threadIdx.x;
    uint64_t stride = (uint64_t)gridDim.x * blockDim.x;

    for (uint64_t n = idx; n < total; n += stride) {
        if (g_found) return;

        // konwersja z indeksu na haslo
        char guess[8];
        uint64_t rem = n;
        for (int p = L - 1; p >= 0; --p) {
            int digit = static_cast<int>(rem % (uint64_t)cs_len);
            rem /= (uint64_t)cs_len;
            guess[p] = s_charset[digit];
        }

        // liczenie md5
        uint8_t sig[16];
        md5_device(guess, L, sig);

        //porownanie
        bool match = true;
        #pragma unroll
        for (int i = 0; i < 16; ++i) {
            if (sig[i] != d_target_const[i]) { match = false; break; }
        }

        if (match) {
            if (atomicCAS(&g_found, 0, 1) == 0) {
                for (int i = 0; i < L; ++i) g_result[i] = guess[i];
                g_result[L] = '\0';
            }
            return;
        }
    }
}

// wersja 2
__global__ void __launch_bounds__(256, 6)  brute_force_kernel_fast(uint64_t total) {
    extern __shared__ char s_charset[];

    for (int i = threadIdx.x; i < d_cs_len_const; i += blockDim.x) {
        s_charset[i] = d_charset_const[i];
    }

    __syncthreads();

    const int L      = d_pwd_len_const;
    const int cs_len = d_cs_len_const;

    uint64_t idx    = blockIdx.x * (uint64_t)blockDim.x + threadIdx.x;
    uint64_t stride = (uint64_t)gridDim.x * blockDim.x;

    for (uint64_t n = idx; n < total; n += stride) {
        if (g_found) return;

        // konwersja z indeksu na haslo
        char guess[8];
        uint64_t rem = n;
        for (int p = L - 1; p >= 0; --p) {
            int digit = static_cast<int>(rem % (uint64_t)cs_len);
            rem /= (uint64_t)cs_len;
            guess[p] = s_charset[digit];
        }

        // liczenie md5
        uint8_t sig[16];
        md5_device_fast(guess, L, sig);

        //porownanie
        bool match = true;
        #pragma unroll
        for (int i = 0; i < 16; ++i) {
            if (sig[i] != d_target_const[i]) { match = false; break; }
        }

        if (match) {
            if (atomicCAS(&g_found, 0, 1) == 0) {
                for (int i = 0; i < L; ++i) g_result[i] = guess[i];
                g_result[L] = '\0';
            }
            return;
        }
    }
}

bool brute_force_gpu(const size_t* len, const uint8_t* target_hash, char* out_guess, const std::string& charset, bool use_fast_variant) {
    const int L = static_cast<int>(*len);
    const int cs_len = static_cast<int>(charset.size());

    // sprzwdza czy alfabet nie jest za duzy
    if (cs_len > 128) {
        fprintf(stderr, "Charset za dlugi dla bufora __constant__ (128).\n");
        return false;
    }

    // mozliwe opcje hasla
    uint64_t total = 1;
    for (int i = 0; i < L; ++i) total *= static_cast<uint64_t>(cs_len);

    // wyslanie stalych parametrow na urzadzenie
    CUDA_CHECK(cudaMemcpyToSymbol(d_charset_const, charset.data(), cs_len));
    CUDA_CHECK(cudaMemcpyToSymbol(d_cs_len_const, &cs_len, sizeof(int)));
    CUDA_CHECK(cudaMemcpyToSymbol(d_pwd_len_const, &L, sizeof(int)));
    CUDA_CHECK(cudaMemcpyToSymbol(d_target_const, target_hash, 16));
    int zero = 0;
    CUDA_CHECK(cudaMemcpyToSymbol(g_found, &zero, sizeof(int)));

    const int block_size = 256;

    uint64_t ideal_blocks = (total + block_size - 1) / block_size;
    const uint64_t max_blocks = 65535ULL * 32ULL;
    const int grid_size = static_cast<int>(std::min<uint64_t>(ideal_blocks, max_blocks));

    const size_t shared_bytes = static_cast<size_t>(cs_len);

    // rozdzielenie na wersje
    if (use_fast_variant) {
        uint8_t template_bytes[64] = {0};
        template_bytes[L] = 0x80;
        uint64_t bits_len = static_cast<uint64_t>(L) * 8ull;
        for (int i = 0; i < 8; ++i)
            template_bytes[56 + i] = static_cast<uint8_t>(bits_len >> (i * 8));
        uint32_t h_w_template[16];
        for (int i = 0; i < 16; ++i) {
            h_w_template[i] = (uint32_t)template_bytes[i*4]
                            | ((uint32_t)template_bytes[i*4+1] << 8)
                            | ((uint32_t)template_bytes[i*4+2] << 16)
                            | ((uint32_t)template_bytes[i*4+3] << 24);
        }
        CUDA_CHECK(cudaMemcpyToSymbol(d_w_template, h_w_template, sizeof(h_w_template)));
        brute_force_kernel_fast<<<grid_size, block_size, shared_bytes>>>(total);
    } else {
        brute_force_kernel<<<grid_size, block_size, shared_bytes>>>(total);
    }

    CUDA_CHECK(cudaGetLastError());
    CUDA_CHECK(cudaDeviceSynchronize());

    // jesli znalazl to odczytuje haslo
    int found = 0;
    CUDA_CHECK(cudaMemcpyFromSymbol(&found, g_found, sizeof(int)));
    if (found) {
        CUDA_CHECK(cudaMemcpyFromSymbol(out_guess, g_result, L + 1));
    }

    return found != 0;
}