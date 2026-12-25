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
        explicit ShaderCompiler(Config config);

        [[nodiscard]] bool compileStage(const std::string &sourceCode, const std::string &fileName, std::string &log);

    private:
        Config config_;
        GlslIncluder includer_;
};
