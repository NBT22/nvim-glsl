#pragma once

#include <compare>
#include <cstdint>
#include <glslang/Public/ShaderLang.h>
#include <map>
#include <ranges>
#include <string>
#include "BinaryStream.hpp"

class Config
{
    public:
        friend std::hash<Config>;

        Config() = default;
        explicit Config(const BinaryStream &binaryStream);

        bool operator==(const Config &other) const;
        std::strong_ordering operator<=>(const Config &other) const;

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
        std::map<EShLanguage, std::string> stagePreambles_{};
};

template<> struct std::hash<Config>
{
    public:
        size_t operator()(const Config &config) const
        {
            size_t hashValue = 0;
            combineHashes(hashValue, config.valid_, config.debounce_, config.version_);
            for (const std::string &dir: config.relativeIncludeDirs_)
            {
                combineHashes(hashValue, dir);
            }
            for (const std::string &dir: config.systemIncludeDirs_)
            {
                combineHashes(hashValue, dir);
            }
            for (const std::string &preamble: config.stagePreambles_ | std::views::values)
            {
                combineHashes(hashValue, preamble);
            }
            return hashValue;
        }

    private:
        template<typename T, typename... Rest> static void combineHashes(size_t &hashValue,
                                                                         const T &val,
                                                                         const Rest &...vals) noexcept
        {
            static constexpr size_t GOLDEN_RATIO = 0x9e3779b9;
            static constexpr size_t LEFT_SHIFT = 6;
            static constexpr size_t RIGHT_SHIFT = 2;
            hashValue ^= std::hash<T>{}(val) + GOLDEN_RATIO + (hashValue << LEFT_SHIFT) + (hashValue >> RIGHT_SHIFT);
            (combineHashes(hashValue, vals), ...);
        }
};
