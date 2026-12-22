#include <cstdint>
#include <optional>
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
    const size_t length = read<size_t>(binary);
    if (length == 0)
    {
        return "";
    }
    std::string output;
    output.reserve(length + 1);
    for (size_t i = 0; i < length; i++)
    {
        output.push_back(read<char>(binary));
    }
    output.push_back('\0');
    return output;
}
template<> std::vector<std::string> read<std::vector<std::string>>(const void *&binary)
{
    const size_t length = read<size_t>(binary);
    if (length == 0)
    {
        return {};
    }
    std::vector<std::string> output;
    output.reserve(length);
    for (size_t i = 0; i < length; i++)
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

Config::Config(const void *binary): debounce_(read<uint32_t>(binary))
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
    // TODO: Loading the preambles will be Fun™
}

bool Config::isValid() const
{
    return valid_;
}
