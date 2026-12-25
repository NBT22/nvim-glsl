#include <filesystem>
#include <fstream>
#include <glslang/MachineIndependent/Versions.h>
#include <glslang/Public/ResourceLimits.h>
#include <glslang/Public/ShaderLang.h>
#include <iostream>
#include <list>
#include <SPIRV/GlslangToSpv.h>
#include "ShaderCompiler.hpp"

namespace
{
EShLanguage fileNameToLanguage(const std::string &fileName)
{
    if (fileName.ends_with(".vert"))
    {
        return EShLangVertex;
    }
    if (fileName.ends_with(".tesc"))
    {
        return EShLangTessControl;
    }
    if (fileName.ends_with(".tese"))
    {
        return EShLangTessEvaluation;
    }
    if (fileName.ends_with(".geom"))
    {
        return EShLangGeometry;
    }
    if (fileName.ends_with(".frag"))
    {
        return EShLangFragment;
    }
    if (fileName.ends_with(".comp"))
    {
        return EShLangCompute;
    }
    if (fileName.ends_with(".rgen"))
    {
        return EShLangRayGen;
    }
    if (fileName.ends_with(".rint"))
    {
        return EShLangIntersect;
    }
    if (fileName.ends_with(".rahit"))
    {
        return EShLangAnyHit;
    }
    if (fileName.ends_with(".rchit"))
    {
        return EShLangClosestHit;
    }
    if (fileName.ends_with(".rmiss"))
    {
        return EShLangMiss;
    }
    if (fileName.ends_with(".rcall"))
    {
        return EShLangCallable;
    }
    if (fileName.ends_with(".task"))
    {
        return EShLangTask;
    }
    if (fileName.ends_with(".mesh"))
    {
        return EShLangMesh;
    }
    return EShLangCount;
}
} // namespace

glslang::TShader::Includer::IncludeResult *ShaderCompiler::GlslIncluder::includeSystem(const char *requestedFile,
                                                                                       const char * /*requestingFile*/,
                                                                                       const size_t /*includeDepth*/)
{
    for (const std::string &dir: config_.systemIncludeDirs())
    {
        if (std::filesystem::is_regular_file(dir + requestedFile))
        {
            std::ifstream header(std::filesystem::path(dir + requestedFile).c_str());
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
        if (std::filesystem::is_regular_file(dir + requestedFile))
        {
            std::ifstream header(std::filesystem::path(dir + requestedFile).c_str());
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

bool ShaderCompiler::compileStage(const std::string &sourceCode, const std::string &fileName, std::string &log)
{
    const EShLanguage shaderStage = fileNameToLanguage(fileName);
    if (shaderStage == EShLangCount)
    {
        log = "Unable to determine shader stage from file extension!";
        return false;
    }
    glslang::TShader shader(shaderStage);
    const int sourceCodeLength = sourceCode.length();
    const char *sourceCodeStr = sourceCode.c_str();
    const char *sourceFileName = fileName.c_str();
    shader.setStringsWithLengthsAndNames(&sourceCodeStr, &sourceCodeLength, &sourceFileName, 1);
    static constexpr int GL_KHR_VULKAN_GLSL_SPEC_VERSION = 100;
    shader.setEnvInput(glslang::EShSourceGlsl, shaderStage, glslang::EShClientVulkan, GL_KHR_VULKAN_GLSL_SPEC_VERSION);
    shader.setEnvClient(glslang::EShClientVulkan, glslang::EShTargetVulkan_1_2);
    shader.setEnvTarget(glslang::EShTargetSpv, glslang::EShTargetSpv_1_5);
    shader.setEnhancedMsgs();
    shader.setPreamble(config_.stagePreamble(shaderStage).c_str());

    static constexpr EShMessages MESSAGES = static_cast<EShMessages>(EShMsgSpvRules | EShMsgVulkanRules);
    static constexpr int DEFAULT_GLSL_VERSION = 460;
    if (!shader.parse(GetDefaultResources(), DEFAULT_GLSL_VERSION, false, MESSAGES, includer_))
    {
        log = std::string{"GLSL Parsing Failed:\n"} + shader.getInfoLog();
        return false;
    }

    glslang::TProgram program;
    program.addShader(&shader);

    if (!program.link(MESSAGES))
    {
        log = std::string{"GLSL Linking Failed:\n"} + shader.getInfoLog();
        return false;
    }

    return true;
}
