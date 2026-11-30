#include "mboit_block.hh"
#include <triengine/renderer/renderer_base.hh>
#include <triengine/core/shader.hh>

#include <cmath>

namespace triengine::renderer
{
    namespace
    {
        using layout = mboit_uniform_buffer::layout;

        // The offsets of the block in MBOIT.glsl
        static_assert(layout::offset_of<&mboit_block::u_mboitLogNear>() == 4);
        static_assert(layout::offset_of<&mboit_block::u_mboitInvLogRange>() == 8);
        static_assert(layout::buffer_size_for(0) == 16);
    } // namespace

    mboit_block make_mboit_block(const render_context& render_ctx, const mboit_pass pass)
    {
        // Near and far plane distances, back out of the projection matrix.
        const mat4_f32& proj = render_ctx.projection;
        const bool ortho = proj(3, 3) == 1.0f;
        float near_dist = ortho ? (proj(2, 3) + 1.0f) / proj(2, 2) : proj(2, 3) / (proj(2, 2) - 1.0f);
        float far_dist = ortho ? (proj(2, 3) - 1.0f) / proj(2, 2) : proj(2, 3) / (proj(2, 2) + 1.0f);
        if (!(std::isfinite(near_dist) && std::isfinite(far_dist) && near_dist > 0.0f && far_dist > near_dist)) {
            near_dist = 0.1f;
            far_dist = 100.0f;
        }

        const float log_near = std::log(near_dist);
        return mboit_block{ 
            static_cast<int32_t>(pass), 
            log_near, 
            1.0f / (std::log(far_dist) - log_near) 
        };
    }

    void verify_mboit_block(const core::shader_program& program)
    {
        layout::verify(
            program.id(), 
            mboit_uniform_buffer::type(), 
            mboit_block::glsl_block_name(), 
            kMboitBlockBindingPointIndex
        );
    }

} // namespace
