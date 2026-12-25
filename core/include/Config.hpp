#pragma once

#include <cstdint>
#include <glslang/Public/ShaderLang.h>
#include <string>
#include <unordered_map>

class Config
{
    public:
        // TODO: This is an exceptionally unsafe function :3
        explicit Config(const void *binary);

        [[nodiscard]] bool valid() const;
        [[nodiscard]] uint64_t debounceMs() const;
        [[nodiscard]] glslang::EshTargetClientVersion targetClientVersion() const;
        [[nodiscard]] const std::vector<std::string> &relativeIncludeDirs() const;
        [[nodiscard]] const std::vector<std::string> &systemIncludeDirs() const;
        [[nodiscard]] const std::string &stagePreamble(EShLanguage stage) const;

    private:
        static constexpr uint32_t DEFAULT_DEBOUNCE_MS = 200;

        bool valid_{true};
        uint64_t debounce_{DEFAULT_DEBOUNCE_MS};
        glslang::EshTargetClientVersion version_{glslang::EShTargetVulkan_1_2};
        std::vector<std::string> relativeIncludeDirs_{};
        std::vector<std::string> systemIncludeDirs_{};
        std::unordered_map<EShLanguage, std::string> stagePreambles_{};
};
