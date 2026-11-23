#ifndef ENGINE_RENDER_PIPELINE_HPP
#define ENGINE_RENDER_PIPELINE_HPP

#include <string>
#include <unordered_map>

#include <Metal/Metal.hpp>
#include <QuartzCore/QuartzCore.hpp>

namespace engine
{
    struct RPShader
    {
        std::string name;
        NS::SharedPtr<MTL::Function> function;
    };

    enum class RPFunctionRole
    {
        VertexEntry,
        FragmentEntry,
        ComputeEntry
    };

    enum class RPResult
    {
        RP_Success = 0,
        RP_Failure,
        RP_Unknown,
        RP_InvalidFunctionNames,
        RP_InvalidSource
    };

    class RenderPipeline
    {
      public:
        explicit RenderPipeline() = default;
        virtual ~RenderPipeline() = default;

        void build( const std::string& sourceFileName, const std::unordered_map<RPFunctionRole, std::string>& roles,
                    MTL::PixelFormat colorFmt );
        void beginRenderPass( const MTL::Texture* texture, MTL::LoadAction load, MTL::StoreAction store,
                              const MTL::ClearColor& clearColor );
        void endRenderPass();
        void commit();

        MTL::RenderCommandEncoder* getCommendEncoder() const;
        MTL::RenderPipelineState* getState() const;
        const RPShader& getFunction( RPFunctionRole role ) const;

      private:
        MTL::Device* m_device                                     = nullptr; // Borrowed
        CA::MetalLayer* m_layer                                   = nullptr; // Borrowed
        NS::SharedPtr<MTL::RenderCommandEncoder> m_encoder        = nullptr;
        NS::SharedPtr<MTL::CommandQueue> m_queue                  = nullptr;
        NS::SharedPtr<MTL::Library> m_library                     = nullptr;
        NS::SharedPtr<MTL::RenderPipelineDescriptor> m_descriptor = nullptr;
        NS::SharedPtr<MTL::RenderPipelineState> m_state           = nullptr;
        std::unordered_map<RPFunctionRole, RPShader> m_functions;
    };
} // namespace engine

#endif // ENGINE_RENDER_PIPELINE_HPP
