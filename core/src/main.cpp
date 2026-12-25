#include <cstdint>
#include <glslang/Public/ShaderLang.h>
#include <iostream>
#include <vector>
#include "Config.hpp"
#include "ShaderCompiler.hpp"

namespace
{
enum class MessageType : uint8_t
{
    DONE = 0,
    CONFIG = 1,
    LINT = 2,
};

template<typename T> T read()
{
    std::vector<char> data;
    data.resize(sizeof(T));
    std::cin.read(data.data(), sizeof(T));
    return *reinterpret_cast<T *>(data.data());
}
template<> std::string read<std::string>()
{
    uint64_t size = read<uint64_t>();
    std::vector<char> data;
    data.resize(size + 1);
    std::cin.read(data.data(), static_cast<int64_t>(size));
    data.at(size) = '\0';
    return {data.data(), size};
}
template<> std::vector<char> read<std::vector<char>>()
{
    uint64_t size = read<uint64_t>();
    std::vector<char> data;
    data.resize(size);
    std::cin.read(data.data(), static_cast<int64_t>(size));
    return data;
}
} // namespace

int main()
{
    MessageType messageType = read<MessageType>();
    if (messageType != MessageType::CONFIG)
    {
        return -1;
    }

    Config config = Config(read<std::vector<char>>().data());
    ShaderCompiler shaderCompiler = ShaderCompiler(config);

    while (true)
    {
        std::cin.read(reinterpret_cast<char *>(&messageType), 1);
        switch (messageType)
        {
            case MessageType::DONE:
                return 0;
            case MessageType::CONFIG:
                return -1;
            case MessageType::LINT:
                const std::string fileName = read<std::string>();
                const std::string sourceCode = read<std::string>();
                std::string log = "";
                std::cout << shaderCompiler.compileStage(sourceCode, fileName, log) << std::endl;
                std::cout << log << std::endl;
                break;
        }
    }

    return 0;
}
