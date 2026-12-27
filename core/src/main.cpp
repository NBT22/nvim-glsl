#include <cstdint>
#include <cstdio>
#include <glslang/Public/ShaderLang.h>
#include <iostream>
#include <vector>
#include "Config.hpp"
#include "ShaderCompiler.hpp"

namespace
{
enum class MessageType : uint8_t
{
    EXIT = 0,
    INVALID = 1,
    CONFIG_REQUEST = 2,
    CONFIG_SUCCESS = 3,
    CONFIG_FAILED = 4,
    LINT_REQUEST = 5,
    LINT_SUCCESS = 6,
    LINT_FAILED = 7,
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

template<typename T> void write(const T *data, uint64_t length)
{
    std::cout.write(reinterpret_cast<const char *>(data), length * sizeof(T));
}

template<typename T> void write(const T &val)
{
    write(&val, 1);
}
template<> void write<bool>(const bool &val)
{
    const uint8_t byte = val ? 1 : 0;
    write(byte);
}
template<> void write<std::string>(const std::string &val)
{
    const size_t length = val.length();
    std::cout.write(reinterpret_cast<const char *>(&length), sizeof(length));
    write(val.c_str(), val.length());
}
template<> void write<std::vector<std::string>>(const std::vector<std::string> &val)
{
    write(val.size());
    for (const std::string &str: val)
    {
        write(str);
    }
}
} // namespace

int main()
{
    std::vector<char> configVector;
    Config config;
    while (read<MessageType>() != MessageType::CONFIG_REQUEST ||
           (configVector = read<std::vector<char>>(), config = Config(configVector.data()), !config.valid()))
    {
        write<MessageType>(MessageType::CONFIG_FAILED);
        std::cout.flush();
        break;
    }

    ShaderCompiler shaderCompiler = ShaderCompiler(config);

    write<MessageType>(MessageType::CONFIG_SUCCESS);
    std::cout.flush();

    while (true)
    {
        switch (read<MessageType>())
        {
            case MessageType::EXIT:
                return 0;
            case MessageType::INVALID:
            case MessageType::CONFIG_REQUEST:
            case MessageType::CONFIG_SUCCESS:
            case MessageType::CONFIG_FAILED:
            case MessageType::LINT_SUCCESS:
            case MessageType::LINT_FAILED:
                write<MessageType>(MessageType::INVALID);
                std::cout.flush();
                break;
            case MessageType::LINT_REQUEST:
                const uint64_t bufferNumber = read<uint64_t>();
                const std::string fileName = read<std::string>();
                const std::string sourceCode = read<std::string>();

                const std::vector<ShaderCompiler::Diagnostic> diagnostics = shaderCompiler.compileStage(sourceCode,
                                                                                                        fileName);
                if (diagnostics.empty())
                {
                    write<MessageType>(MessageType::LINT_SUCCESS);
                    write<uint64_t>(bufferNumber);
                    write<std::string>("Linting successful!! :3");
                    std::cout.flush();
                    break;
                }
                write<MessageType>(MessageType::LINT_FAILED);
                write<uint64_t>(bufferNumber);
                write<uint64_t>(diagnostics.size());
                for (const ShaderCompiler::Diagnostic &diagnostic: diagnostics)
                {
                    if (diagnostic.filename != fileName)
                    {
                        // TODO: Put diagnostics from includes on their line instead of ignoring them
                        continue;
                    }
                    write<std::string>(diagnostic.message);
                    write<uint64_t>(diagnostic.line);
                    write<uint64_t>(diagnostic.column);
                    write<ShaderCompiler::Diagnostic::Severity>(diagnostic.severity);
                }
                std::cout.flush();
                break;
        }
    }

    return 0;
}
