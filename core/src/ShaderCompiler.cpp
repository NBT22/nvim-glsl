#include <algorithm>
#include <charconv>
#include <filesystem>
#include <format>
#include <fstream>
#include <glslang/MachineIndependent/Versions.h>
#include <glslang/Public/ResourceLimits.h>
#include <glslang/Public/ShaderLang.h>
#include <iostream>
#include <list>
#include <optional>
#include <ranges>
#include <regex>
#include <SPIRV/GlslangToSpv.h>
#include <unordered_set>
#include "ShaderCompiler.hpp"

namespace
{
const char *languageToString(const EShLanguage shaderStage)
{
    switch (shaderStage)
    {
        case EShLangVertex:
            return "vert";
        case EShLangTessControl:
            return "tesc";
        case EShLangTessEvaluation:
            return "tese";
        case EShLangGeometry:
            return "geom";
        case EShLangFragment:
            return "frag";
        case EShLangCompute:
            return "comp";
        case EShLangRayGen:
            return "rgen";
        case EShLangIntersect:
            return "rint";
        case EShLangAnyHit:
            return "rahit";
        case EShLangClosestHit:
            return "rchit";
        case EShLangMiss:
            return "rmiss";
        case EShLangCallable:
            return "rcall";
        case EShLangTask:
            return "task";
        case EShLangMesh:
            return "mesh";
        default:
            return "[INVALID STADER STAGE]";
    }
}
EShLanguage stringToLanguage(const std::string &str)
{
    static constexpr std::array SHADER_STAGES = {
        EShLangVertex,
        EShLangTessControl,
        EShLangTessEvaluation,
        EShLangGeometry,
        EShLangFragment,
        EShLangCompute,
        EShLangRayGen,
        EShLangIntersect,
        EShLangAnyHit,
        EShLangClosestHit,
        EShLangMiss,
        EShLangCallable,
        EShLangTask,
        EShLangMesh,
    };
    if (str != languageToString(EShLangCount))
    {
        for (EShLanguage shaderStage: SHADER_STAGES)
        {
            if (str == languageToString(shaderStage))
            {
                return shaderStage;
            }
        }
    }
    return EShLangCount;
}
EShLanguage filenameToLanguage(const std::string &filename)
{
    size_t pos = filename.find_last_of('.');
    if (pos == std::string::npos)
    {
        return EShLangCount;
    }
    return stringToLanguage(filename.substr(pos + 1));
}

std::string wrapHeader(const std::string &sourceCode)
{
    static const std::regex ENTRYPOINT_MATCHER{R"/(void\s+main\s*\(\s*\))/"};
    return std::format("#version 460\n{}\n{}\n",
                       sourceCode,
                       std::regex_search(sourceCode, ENTRYPOINT_MATCHER) ? "" : "void main() {}");
}

std::optional<uint64_t> stringToUint64(std::string str)
{
    uint64_t value = 0;
    const char *end = str.data() + str.size();
    std::from_chars_result result = std::from_chars(str.c_str(), end, value);
    if (result.ec == std::errc{} && result.ptr == end)
    {
        return value;
    }
    return std::nullopt;
}

std::vector<ShaderCompiler::Diagnostic> parseDiagnostics(const std::string &log)
{
    static const std::string PREFIX_MATCHER_STRING = "^(ERROR|WARNING|INTERNAL ERROR|UNIMPLEMENTED|NOTE|UNKNOWN ERROR)";
    static const std::regex PREFIX_MATCHER{PREFIX_MATCHER_STRING};
    // This will fail to match on a file path that contains a colon. I don't actually care though ¯\_(ツ)_/¯
    static const std::regex MATCHER{PREFIX_MATCHER_STRING + R"/(: ([^:]+):(\d+):(\d+): (.+)$)/"};
    static constexpr uint32_t SEVERITY_GROUP_INDEX = 1;
    static constexpr uint32_t FILENAME_GROUP_INDEX = 2;
    static constexpr uint32_t LINE_GROUP_INDEX = 3;
    static constexpr uint32_t COLUMN_GROUP_INDEX = 4;
    static constexpr uint32_t MESSAGE_GROUP_INDEX = 5;
    std::vector<ShaderCompiler::Diagnostic> diagnostics;
    std::istringstream lines(log);
    for (std::string line; std::getline(lines, line);)
    {
        if (line.empty())
        {
            continue;
        }
        if (!std::regex_search(line, PREFIX_MATCHER))
        {
            if (diagnostics.empty())
            {
                continue;
            }
            diagnostics.back().message += line;
        }
        std::smatch capturingGroups;
        if (std::regex_search(line, capturingGroups, MATCHER))
        {
            std::optional<uint64_t> lineNumber = stringToUint64(capturingGroups.str(LINE_GROUP_INDEX));
            std::optional<uint64_t> col = stringToUint64(capturingGroups.str(COLUMN_GROUP_INDEX));
            if (!lineNumber.has_value() || !col.has_value())
            {
                continue;
            }
            const std::string &severityString = capturingGroups.str(SEVERITY_GROUP_INDEX);
            ShaderCompiler::Diagnostic::Severity severity = ShaderCompiler::Diagnostic::Severity::ERROR;
            if (severityString == "WARNING")
            {
                severity = ShaderCompiler::Diagnostic::Severity::WARN;
            } else if (severityString == "NOTE")
            {
                severity = ShaderCompiler::Diagnostic::Severity::INFO;
            } else
            {
                severity = ShaderCompiler::Diagnostic::Severity::ERROR;
            }
            const std::string message = capturingGroups.str(MESSAGE_GROUP_INDEX);
            if (message != "'#pragma once' : not implemented ") // Suppress since I don't care
            {
                diagnostics.emplace_back(message,
                                         capturingGroups.str(FILENAME_GROUP_INDEX),
                                         lineNumber.value() - 1,
                                         col.value() - 1,
                                         severity);
            }
        }
    }
    return diagnostics;
}
} // namespace

glslang::TShader::Includer::IncludeResult *ShaderCompiler::GlslIncluder::includeSystem(const char *requestedFile,
                                                                                       const char * /*requestingFile*/,
                                                                                       const size_t /*includeDepth*/)
{
    for (const std::string &dir: config_.systemIncludeDirs())
    {
        if (std::filesystem::is_regular_file(dir + "/" + requestedFile))
        {
            std::ifstream header(std::filesystem::path(dir + "/" + requestedFile).c_str());
            std::stringstream headerSourceBuffer;
            headerSourceBuffer << header.rdbuf();
            const std::scoped_lock lock{mutex_};
            std::string &sourceCode = headerSources_.emplace_back(headerSourceBuffer.str());
            includeResults_.emplace_back(requestedFile, sourceCode.c_str(), sourceCode.length(), &sourceCode);
            return &includeResults_.back();
        }
    }
    return nullptr;
}

glslang::TShader::Includer::IncludeResult *ShaderCompiler::GlslIncluder::includeLocal(const char *requestedFile,
                                                                                      const char * /*requestingFile*/,
                                                                                      const size_t /*includeDepth*/)
{
    for (const std::string &dir: config_.relativeIncludeDirs())
    {
        if (std::filesystem::is_regular_file(dir + "/" + requestedFile))
        {
            std::ifstream header(std::filesystem::path(dir + "/" + requestedFile).c_str());
            std::stringstream headerSourceBuffer;
            headerSourceBuffer << header.rdbuf();
            const std::scoped_lock lock{mutex_};
            std::string &sourceCode = headerSources_.emplace_back(headerSourceBuffer.str());
            includeResults_.emplace_back(requestedFile, sourceCode.c_str(), sourceCode.length(), &sourceCode);
            return &includeResults_.back();
        }
    }
    return nullptr;
}

void ShaderCompiler::GlslIncluder::releaseInclude(IncludeResult *data)
{
    if (data == nullptr)
    {
        return;
    }

    const std::scoped_lock lock{mutex_};

    std::erase_if(headerSources_, [&data](const std::string &str) -> bool { return &str == data->userData; });

    const auto resultMatches = [&data](const IncludeResult &result) -> bool {
        return result.userData == data->userData;
    };
    std::erase_if(includeResults_, resultMatches);
}

ShaderCompiler::ShaderCompiler(Config config): config_(std::move(config)), includer_(config_) {}

std::vector<ShaderCompiler::Diagnostic> ShaderCompiler::compileStage(const std::string &sourceCode,
                                                                     const std::string &filename)
{
    static const std::regex PRAGMA_ONCE_MATCHER{R"/(^\s*#\s*pragma\s+once.*$)/"};

    const EShLanguage shaderStage = filenameToLanguage(filename);
    if (shaderStage == EShLangCount)
    {
        std::istringstream lines(sourceCode);
        for (std::string line; std::getline(lines, line);)
        {
            if (line == "#pragma once" || std::regex_match(line, PRAGMA_ONCE_MATCHER))
            {
                return compileHeader_(sourceCode, filename);
            }
        }
        return {
            Diagnostic{
                .message = "Unable to determine shader stage from file extension!",
                .filename = filename,
                .line = 0,
                .column = 0,
                .severity = Diagnostic::Severity::ERROR,
            },
        };
    }
    return compile_(sourceCode, filename, shaderStage);
}

std::vector<ShaderCompiler::Diagnostic> ShaderCompiler::compileHeader_(const std::string &sourceCode,
                                                                       const std::string &filename)
{
    std::unordered_set<EShLanguage> stages;
    std::istringstream lines(sourceCode);
    for (std::string line; std::getline(lines, line);)
    {
        static const std::regex SOURCE_TYPES_MATCHER{R"/(^\s*#\s*pragma\s+nvim_glsl\s+source_types\(([^()/]+)\).*$)/"};
        std::smatch capturingGroups;
        if (std::regex_match(line, capturingGroups, SOURCE_TYPES_MATCHER))
        {
            for (std::ranges::subrange<std::string::const_iterator> part:
                 std::views::split(capturingGroups.str(1), ','))
            {
                const EShLanguage shaderStage = stringToLanguage(std::string{part.begin(), part.end()});
                if (shaderStage != EShLangCount)
                {
                    stages.emplace(shaderStage);
                }
            }
        }
    }
    if (stages.empty())
    {
        return {
            Diagnostic{
                .message = "Unable to determine shader stage from file extension!",
                .filename = filename,
                .line = 0,
                .column = 0,
                .severity = Diagnostic::Severity::ERROR,
            },
        };
    }
    const size_t sourceLineCount = std::ranges::count(sourceCode, '\n');
    const std::string wrappedCode = wrapHeader(sourceCode);
    std::vector<ShaderCompiler::Diagnostic> diagnostics;
    for (const EShLanguage shaderStage: stages)
    {
        std::vector<ShaderCompiler::Diagnostic> stageDiagnostics = compile_(wrappedCode, filename, shaderStage);
        for (ShaderCompiler::Diagnostic &diagnostic: stageDiagnostics)
        {
            diagnostic.line--; // We insert the `#version 460` before the shader
            if (diagnostic.line > sourceLineCount)
            {
                diagnostic.line = 0;
                diagnostic.column = 0;
            }
        }
        diagnostics.insert(diagnostics.end(), stageDiagnostics.begin(), stageDiagnostics.end());
    }
    return diagnostics;
}

std::vector<ShaderCompiler::Diagnostic> ShaderCompiler::compile_(const std::string &sourceCode,
                                                                 const std::string &filename,
                                                                 const EShLanguage shaderStage)
{
    glslang::TShader shader(shaderStage);
    const int sourceCodeLength = static_cast<int>(sourceCode.length());
    const char *sourceCodeStr = sourceCode.c_str();
    const char *sourceFilename = filename.c_str();
    shader.setStringsWithLengthsAndNames(&sourceCodeStr, &sourceCodeLength, &sourceFilename, 1);
    static constexpr int GL_KHR_VULKAN_GLSL_SPEC_VERSION = 100;
    shader.setEnvInput(glslang::EShSourceGlsl, shaderStage, glslang::EShClientVulkan, GL_KHR_VULKAN_GLSL_SPEC_VERSION);
    shader.setEnvClient(glslang::EShClientVulkan, glslang::EShTargetVulkan_1_2);
    shader.setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_5);
    shader.setEnhancedMsgs();
    shader.setPreamble(config_.stagePreamble(shaderStage).c_str());

    static constexpr EShMessages MESSAGES = static_cast<EShMessages>(EShMsgSpvRules |
                                                                     EShMsgVulkanRules |
                                                                     EShMsgDisplayErrorColumn |
                                                                     EShMsgCascadingErrors);
    static constexpr int DEFAULT_GLSL_VERSION = 460;
    if (!shader.parse(GetDefaultResources(), DEFAULT_GLSL_VERSION, false, MESSAGES, includer_))
    {
        std::cerr << shader.getInfoLog() << std::endl;
        return parseDiagnostics(shader.getInfoLog());
    }

    glslang::TProgram program;
    program.addShader(&shader);
    (void)program.link(MESSAGES); // We'll parse the log either way so it doesn't matter what messages we get here

    return parseDiagnostics(shader.getInfoLog());
}
