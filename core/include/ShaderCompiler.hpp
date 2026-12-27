#pragma once

#include <glslang/Public/ShaderLang.h>
#include <mutex>
#include "Config.hpp"

class ShaderCompiler
{
        class GlslIncluder: public glslang::TShader::Includer
        {
            public:
                explicit GlslIncluder(const Config &config): config_(config) {}

                IncludeResult *includeSystem(const char *requestedFile,
                                             const char *requestingFile,
                                             size_t includeDepth) override;

                IncludeResult *includeLocal(const char *requestedFile,
                                            const char *requestingFile,
                                            size_t includeDepth) override;

                void releaseInclude(IncludeResult *data) override;

            private:
                std::mutex mutex_;

                const Config &config_;
                std::list<IncludeResult> includeResults_{};
                std::list<std::string> headerSources_;
        };

    public:
        struct Diagnostic
        {
                /// Must match Lua type @code vim.diagnostic.Severity@endcode
                enum class Severity : uint8_t
                {
                    ERROR = 1,
                    WARN = 2,
                    INFO = 3,
                    HINT = 4,
                };

                std::string message;
                std::string filename;
                uint64_t line;
                uint64_t column;
                Severity severity;
        };

        explicit ShaderCompiler(Config config);

        [[nodiscard]] std::vector<Diagnostic> compileStage(const std::string &sourceCode, const std::string &filename);

    private:
        [[nodiscard]] std::vector<Diagnostic> compileHeader_(const std::string &sourceCode,
                                                             const std::string &filename);
        [[nodiscard]] std::vector<Diagnostic> compile_(const std::string &sourceCode,
                                                       const std::string &filename,
                                                       EShLanguage shaderStage);
        Config config_;
        GlslIncluder includer_;
};
