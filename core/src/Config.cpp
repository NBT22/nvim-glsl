#include <compare>
#include <cstdint>
#include <optional>
#include <sstream>
#include <string>
#include "Config.hpp"
#include "glslang/Public/ShaderLang.h"

namespace
{
template<typename T> T read(const void *&binary)
{
    const T *const value = static_cast<const T *const>(binary);
    binary = static_cast<const char *>(binary) + sizeof(T);
    return *value;
}
template<> std::string read<std::string>(const void *&binary)
{
    const uint64_t length = read<uint64_t>(binary);
    if (length == 0)
    {
        return "";
    }
    std::string output;
    output.reserve(length);
    for (uint64_t i = 0; i < length; i++)
    {
        output.push_back(read<char>(binary));
    }
    return output;
}
template<> std::vector<std::string> read<std::vector<std::string>>(const void *&binary)
{
    const uint64_t length = read<uint64_t>(binary);
    if (length == 0)
    {
        return {};
    }
    std::vector<std::string> output;
    output.reserve(length);
    for (uint64_t i = 0; i < length; i++)
    {
        output.emplace_back(read<std::string>(binary));
    }
    return output;
}
std::optional<glslang::EshTargetClientVersion> getClientVersion(const std::string &targetVersionString)
{
    if (targetVersionString == "vulkan1.0")
    {
        return glslang::EShTargetVulkan_1_0;
    }
    if (targetVersionString == "vulkan1.1")
    {
        return glslang::EShTargetVulkan_1_1;
    }
    if (targetVersionString == "vulkan1.2")
    {
        return glslang::EShTargetVulkan_1_2;
    }
    if (targetVersionString == "vulkan1.3")
    {
        return glslang::EShTargetVulkan_1_3;
    }
    if (targetVersionString == "vulkan1.4")
    {
        return glslang::EShTargetVulkan_1_4;
    }
    return std::nullopt;
}
} // namespace

Config::Config(const void *binary): debounce_(read<uint64_t>(binary))
{
    const std::string targetVersionString = read<std::string>(binary);
    if (!targetVersionString.empty())
    {
        std::optional<glslang::EshTargetClientVersion> clientVersion = getClientVersion(targetVersionString);
        if (!clientVersion.has_value())
        {
            valid_ = false;
            return;
        }
        version_ = clientVersion.value();
    }
    relativeIncludeDirs_ = read<std::vector<std::string>>(binary);
    systemIncludeDirs_ = read<std::vector<std::string>>(binary);

    const std::vector<std::string> defines = read<std::vector<std::string>>(binary);
    const std::vector<std::string> implicitExtensions = read<std::vector<std::string>>(binary);
    std::stringstream preambleString{};
    for (const std::string &extension: implicitExtensions)
    {
        preambleString << "#extension " << extension << " : require\n";
    }
    for (const std::string &define: defines)
    {
        preambleString << "#define " << define << '\n';
    }
    preambleString << read<std::string>(binary) << '\n';

    const auto createStagePreamble = [this, &binary, &preambleString](const EShLanguage stage) -> void {
        const std::vector<std::string> stageDefines = read<std::vector<std::string>>(binary);
        std::stringstream stagePreambleString{};
        stagePreambleString << preambleString.str();
        for (const std::string &define: stageDefines)
        {
            stagePreambleString << "#define " << define << '\n';
        }
        stagePreambles_[stage] = stagePreambleString.str();
    };
    createStagePreamble(EShLangVertex);
    createStagePreamble(EShLangTessControl);
    createStagePreamble(EShLangTessEvaluation);
    createStagePreamble(EShLangGeometry);
    createStagePreamble(EShLangFragment);
    createStagePreamble(EShLangCompute);
    createStagePreamble(EShLangRayGen);
    createStagePreamble(EShLangIntersect);
    createStagePreamble(EShLangAnyHit);
    createStagePreamble(EShLangClosestHit);
    createStagePreamble(EShLangMiss);
    createStagePreamble(EShLangCallable);
    createStagePreamble(EShLangTask);
    createStagePreamble(EShLangMesh);
}

bool Config::operator==(const Config &other) const
{
    return this == &other || (this->valid_ == other.valid_ &&
                              this->debounce_ == other.debounce_ &&
                              this->version_ == other.version_ &&
                              this->relativeIncludeDirs_ == other.relativeIncludeDirs_ &&
                              this->systemIncludeDirs_ == other.systemIncludeDirs_ &&
                              this->stagePreambles_ == other.stagePreambles_);
}
std::strong_ordering Config::operator<=>(const Config &other) const
{
    if (*this == other)
    {
        return std::strong_ordering::equal;
    }
    if (std::hash<Config>{}(*this) < std::hash<Config>{}(other))
    {
        return std::strong_ordering::less;
    }
    return std::strong_ordering::greater;
}

bool Config::valid() const
{
    return valid_;
}

uint64_t Config::debounceMs() const
{
    return debounce_;
}

glslang::EshTargetClientVersion Config::targetClientVersion() const
{
    return version_;
}

const std::vector<std::string> &Config::relativeIncludeDirs() const
{
    return relativeIncludeDirs_;
}

const std::vector<std::string> &Config::systemIncludeDirs() const
{
    return systemIncludeDirs_;
}

const std::string &Config::stagePreamble(EShLanguage stage) const
{
    return stagePreambles_.at(stage);
}
