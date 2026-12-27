#include <cstdint>
#include <cstdio>
#include <glslang/Public/ShaderLang.h>
#include <iostream>
#include <unordered_map>
#include <vector>
#include "Config.hpp"
#include "ShaderCompiler.hpp"

namespace
{
std::unordered_map<Config, ShaderCompiler> shaderCompilersByConfig;
std::unordered_map<std::string, ShaderCompiler &> shaderCompilersByFile;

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

inline void handleConfigRequest()
{
    const uint64_t bufferNumber = read<uint64_t>();
    const std::string filename = read<std::string>();
    std::vector<char> configVector = read<std::vector<char>>();
    Config config = Config(configVector.data());
    if (!config.valid())
    {
        write<MessageType>(MessageType::CONFIG_FAILED);
        write<uint64_t>(bufferNumber);
        return;
    }
    if (!shaderCompilersByConfig.contains(config))
    {
        shaderCompilersByConfig.emplace(config, config);
    }
    shaderCompilersByFile.emplace(filename, shaderCompilersByConfig.at(config));
    write<MessageType>(MessageType::CONFIG_SUCCESS);
    write<uint64_t>(bufferNumber);
}
inline void handleLintRequest()
{
    const uint64_t bufferNumber = read<uint64_t>();
    const std::string filename = read<std::string>();
    const std::string sourceCode = read<std::string>();

    if (!shaderCompilersByFile.contains(filename))
    {
        write<MessageType>(MessageType::LINT_FAILED);
        write<uint64_t>(bufferNumber);
        return;
    }
    std::vector<ShaderCompiler::Diagnostic> diagnostics = shaderCompilersByFile.at(filename).compileStage(sourceCode,
                                                                                                          filename);
    // TODO: Put diagnostics from includes on their line instead of ignoring them
    std::erase_if(diagnostics, [&filename](const ShaderCompiler::Diagnostic &diagnostic) -> bool {
        return diagnostic.filename != filename;
    });
    write<MessageType>(MessageType::LINT_SUCCESS);
    write<uint64_t>(bufferNumber);

    write<uint64_t>(diagnostics.size());
    for (const ShaderCompiler::Diagnostic &diagnostic: diagnostics)
    {
        if (diagnostic.filename != filename)
        {
            continue;
        }
        write<std::string>(diagnostic.message);
        write<uint64_t>(diagnostic.line);
        write<uint64_t>(diagnostic.column);
        write<ShaderCompiler::Diagnostic::Severity>(diagnostic.severity);
    }
}
} // namespace

int main()
{
    while (true)
    {
        switch (read<MessageType>())
        {
            case MessageType::EXIT:
                return 0;
            case MessageType::INVALID:
            case MessageType::CONFIG_SUCCESS:
            case MessageType::CONFIG_FAILED:
            case MessageType::LINT_SUCCESS:
            case MessageType::LINT_FAILED:
                write<MessageType>(MessageType::INVALID);
                break;
            case MessageType::CONFIG_REQUEST:
                handleConfigRequest();
                break;
            case MessageType::LINT_REQUEST:
                handleLintRequest();
                break;
        }
        std::cout.flush();
    }

    return 0;
}
