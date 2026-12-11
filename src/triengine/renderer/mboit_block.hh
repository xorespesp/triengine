#pragma once
#include <triengine/common.h>
#include <triengine/core/shader_block_buffer.hh>

#include <cstdint>

namespace triengine::core
{
    class shader_program;
}

namespace triengine::renderer
{
    struct render_context;

    // See: `MboitBlock` of shaders/includes/MBOIT.glsl
    struct mboit_block
    {
        int32_t u_mboitPass;
        float u_mboitLogNear;
        float u_mboitInvLogRange;
        TRIENGINE_GLSL_BLOCK(mboit_block, "MboitBlock", u_mboitPass, u_mboitLogNear, u_mboitInvLogRange)
    };

    // `u_mboitPass`: the transparent objects are drawn once for each, in this order.
    enum class mboit_pass : int32_t
    {
        moment = 0,      // sums how much is absorbed at which depth
        transparent = 1, // blends the colors, weighted by those sums
    };

    // `layout(std140) uniform` of `MboitBlock`
    using mboit_uniform_buffer = core::shader_block::uniform_buffer<mboit_block>;

    // `binding` of `MboitBlock`
    inline constexpr uint32_t kMboitBlockBindingPointIndex = 2;

    // Texture units of `u_mboitMoment0` and `u_mboitMoments`
    inline constexpr uint32_t kMboitMoment0TextureUnit = 14;
    inline constexpr uint32_t kMboitMomentsTextureUnit = 15;

    mboit_block make_mboit_block(const render_context& render_ctx, mboit_pass pass);

    // Call it after linking a program whose shaders include MBOIT.glsl.
    void verify_mboit_block(const core::shader_program& program);

} // namespace
