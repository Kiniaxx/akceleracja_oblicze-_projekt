#ifndef AO_PROJEKT_CONSTS_H
#define AO_PROJEKT_CONSTS_H
#include <string>

inline const std::string all_chars = "abcdefghijklmnopqrstuvwxyz";
inline constexpr std::string all_nums = "1234567890";
inline const std::string special_chars = "!@#$%^&*()_+{}[]:;'?.,<>?";

inline const std::string full_charset = all_chars + all_nums + special_chars;
#endif //AO_PROJEKT_CONSTS_H
