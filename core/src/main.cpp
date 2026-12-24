#include <cstdint>
#include <glslang/Public/ShaderLang.h>
#include <iostream>
#include <vector>
#include "Config.hpp"

int main()
{
    uint64_t size = 0;
    std::cin.read(reinterpret_cast<char *>(&size), 8);
    std::cout << size << std::endl;
    std::vector<char> data;
    data.resize(size);
    std::cin.read(data.data(), static_cast<int64_t>(size));

    Config config = Config(data.data());
    std::cout << config.stagePreamble(EShLangVertex) << std::endl;
    return 0;
}
