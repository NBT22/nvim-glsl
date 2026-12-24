#include <cstdint>
#include <glslang/Public/ShaderLang.h>
#include <string>
#include <unordered_map>

class Config
{
    public:
        // TODO: This is an exceptionally unsafe function :3
        explicit Config(const void *binary);

        [[nodiscard]] bool isValid() const;
        [[nodiscard]] std::string preamble() const
        {
            return preamble_;
        }

    private:
        static constexpr uint32_t DEFAULT_DEBOUNCE_MS = 200;

        bool valid_{true};
        uint64_t debounce_{DEFAULT_DEBOUNCE_MS};
        glslang::EshTargetClientVersion version_{glslang::EShTargetVulkan_1_2};
        std::vector<std::string> relativeIncludeDirs_{};
        std::vector<std::string> systemIncludeDirs_{};
        std::vector<std::string> defines_{};
        std::vector<std::string> implicitExtensions_{"GL_GOOGLE_include_directive"};
        std::string preamble_{"very real preamble yup totally 100% real"};
        std::unordered_map<EShLanguage, std::string> stagePreamble_{
            {EShLangVertex, "SHADER_STAGE_VERTEX"},
            {EShLangTessControl, "SHADER_STAGE_TESSELLATION_CONTROL"},
            {EShLangTessEvaluation, "SHADER_STAGE_TESSELLATION_EVALUATION"},
            {EShLangGeometry, "SHADER_STAGE_GEOMETRY"},
            {EShLangFragment, "SHADER_STAGE_FRAGMENT"},
            {EShLangCompute, "SHADER_STAGE_COMPUTE"},
            {EShLangRayGen, "SHADER_STAGE_RAYGEN"},
            {EShLangIntersect, "SHADER_STAGE_INTERSECTION"},
            {EShLangAnyHit, "SHADER_STAGE_ANY_HIT"},
            {EShLangClosestHit, "SHADER_STAGE_CLOSEST_HIT"},
            {EShLangMiss, "SHADER_STAGE_MISS"},
            {EShLangCallable, "SHADER_STAGE_CALLABLE"},
            {EShLangTask, "SHADER_STAGE_TASK"},
            {EShLangMesh, "SHADER_STAGE_MESH"},
        };
};
