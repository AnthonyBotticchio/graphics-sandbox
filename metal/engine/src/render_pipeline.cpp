#include "engine/render_pipeline.hpp"

#include "engine/application.hpp"
#include "engine/runtime.hpp"
#include "engine/timers.hpp"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>

extern "C"
{
#include <log.h>
}

using namespace engine;

namespace
{
    std::string loadShaderSource( const std::string& fileName )
    {
        const std::filesystem::path shader_path = engine::get_runtime_dir() / "shader" / fileName;
        std::ifstream file( shader_path, std::ios::in );

        if( !file )
        {
            throw std::runtime_error( "Failed opening shader file: " + shader_path.string() );
        }

        return std::string( std::istreambuf_iterator<char>( file ), std::istreambuf_iterator<char>() );
    }
} // namespace

void RenderPipeline::build( const std::string& sourceFileName,
                            const std::unordered_map<RPFunctionRole, std::string>& roles, MTL::PixelFormat colorFmt )
{
    ENGINE_SCOPED_TIMER( "RPBuild" )
    const std::string& source = loadShaderSource( sourceFileName );
    NS::Error* err            = nullptr;
    MTL::Device* device       = Application::getInstance().device();

    m_library = NS::TransferPtr(
        device->newLibrary( NS::String::string( source.c_str(), NS::UTF8StringEncoding ), nullptr, &err ) );

    if( !m_library )
        throw std::runtime_error( std::string( "Failed to compile shader: " ) +
                                  ( err ? err->localizedDescription()->utf8String() : "Unknown error" ) );

    m_descriptor = NS::TransferPtr( MTL::RenderPipelineDescriptor::alloc()->init() );
    m_descriptor->colorAttachments()->object( 0 )->setPixelFormat( colorFmt );
    for( const auto& [role, name] : roles )
    {
        NS::SharedPtr<MTL::Function> function =
            NS::TransferPtr( m_library->newFunction( NS::String::string( name.c_str(), NS::UTF8StringEncoding ) ) );

        if( !function )
            throw std::runtime_error( "Shader entry point not found: " + name );

        switch( role )
        {
            case RPFunctionRole::VertexEntry:
                m_descriptor->setVertexFunction( function.get() );
                break;
            case RPFunctionRole::FragmentEntry:
                m_descriptor->setFragmentFunction( function.get() );
                break;
            case RPFunctionRole::ComputeEntry:
            default:
                break;
        }

        m_functions.emplace( std::move( role ), RPShader{ std::move( name ), std::move( function ) } );
    }

    m_state = NS::TransferPtr( device->newRenderPipelineState( m_descriptor.get(), &err ) );

    if( !m_state )
        throw std::runtime_error( std::string( "Failed to create render pipeline: " ) +
                                  ( err ? err->localizedDescription()->utf8String() : "Unknown error" ) );

    m_queue = NS::TransferPtr( device->newCommandQueue() );
    if( !m_queue )
        throw std::runtime_error( "Failed to create Metal command queue" );

    m_device = device;
}

void RenderPipeline::beginRenderPass( const MTL::Texture* texture, MTL::LoadAction load, MTL::StoreAction store,
                                      const MTL::ClearColor& clearColor )
{
}

void RenderPipeline::endRenderPass()
{
}

void RenderPipeline::commit()
{
}

MTL::RenderCommandEncoder* RenderPipeline::getCommendEncoder() const
{
    return m_encoder.get();
}

MTL::RenderPipelineState* RenderPipeline::getState() const
{
    return m_state.get();
}

const RPShader& RenderPipeline::getFunction( RPFunctionRole role ) const
{
    return m_functions.at( role );
}
