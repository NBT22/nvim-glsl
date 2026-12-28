#include <cstdint>
#include <format>
#include <glslang/Public/ShaderLang.h>
#include <iostream>
#include <unordered_map>
#include <vector>
#include "BinaryStream.hpp"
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

inline void handleConfigRequest(const BinaryStream &inputStream)
{
    BinaryStream outputStream{};

    const uint64_t bufferNumber = inputStream.read<uint64_t>();
    const std::string filename = inputStream.read<std::string>();
    inputStream.skip<uint64_t>();
    Config config = Config(inputStream);
    if (!config.valid())
    {
        outputStream.write<MessageType>(MessageType::CONFIG_FAILED);
        outputStream.write<uint64_t>(bufferNumber);
        outputStream.flush();
        return;
    }
    if (!shaderCompilersByConfig.contains(config))
    {
        shaderCompilersByConfig.emplace(config, config);
    }
    shaderCompilersByFile.emplace(filename, shaderCompilersByConfig.at(config));
    outputStream.write<MessageType>(MessageType::CONFIG_SUCCESS);
    outputStream.write<uint64_t>(bufferNumber);
    outputStream.flush();
}
inline void handleLintRequest(const BinaryStream &inputStream)
{
    BinaryStream outputStream{};

    const uint64_t bufferNumber = inputStream.read<uint64_t>();
    const std::string filename = inputStream.read<std::string>();
    if (!shaderCompilersByFile.contains(filename))
    {
        outputStream.write<MessageType>(MessageType::LINT_FAILED);
        outputStream.write<uint64_t>(bufferNumber);
        outputStream.flush();
        return;
    }
    const std::string sourceCode = inputStream.read<std::string>();

    std::vector<ShaderCompiler::Diagnostic> diagnostics = shaderCompilersByFile.at(filename).compileStage(sourceCode,
                                                                                                          filename);
    // TODO: Put diagnostics from includes on their line instead of ignoring them
    // std::erase_if(diagnostics, [&filename](const ShaderCompiler::Diagnostic &diagnostic) -> bool {
    //     return diagnostic.filename != filename;
    // });
    outputStream.write<MessageType>(MessageType::LINT_SUCCESS);
    outputStream.write<uint64_t>(bufferNumber);

    outputStream.write<uint64_t>(diagnostics.size());
    for (const ShaderCompiler::Diagnostic &diagnostic: diagnostics)
    {
        outputStream.write<std::string>(std::format("({}): {}", diagnostic.filename, diagnostic.message));
        outputStream.write<uint64_t>(diagnostic.line);
        outputStream.write<uint64_t>(diagnostic.column);
        outputStream.write<ShaderCompiler::Diagnostic::Severity>(diagnostic.severity);
    }
    outputStream.flush();
}
} // namespace

int main()
{
    while (true)
    {
        const BinaryStream inputStream = BinaryStream(std::cin);
        if (inputStream.remainingBytes() < 1)
        {
            continue;
        }
        switch (inputStream.read<MessageType>())
        {
            default:
            {
                BinaryStream outputStream = BinaryStream();
                outputStream.write(MessageType::INVALID);
                outputStream.flush();
                break;
            }
            case MessageType::EXIT:
                return 0;
            case MessageType::CONFIG_REQUEST:
                handleConfigRequest(inputStream);
                break;
            case MessageType::LINT_REQUEST:
                handleLintRequest(inputStream);
                break;
        }
    }

    return 0;
}
