#include <cstdint>
#include <cstddef>
#include <string>

#ifndef AO_PROJEKT_BRUTE_FORCE_GPU_CUH
#define AO_PROJEKT_BRUTE_FORCE_GPU_CUH

bool brute_force_gpu(const size_t* len,
                       const uint8_t* target_hash,
                       char* out_guess,
                       const std::string& charset,
                       bool use_fast_variant = true);

#endif //AO_PROJEKT_BRUTE_FORCE_GPU_CUH
