#include "pcd_renderer.hh"
#include <triengine/renderer/camera_block.hh>
#include <triengine/renderer/lighting_block.hh>
#include <triengine/renderer/mboit_block.hh>
#include <triengine/renderer/phong_shaded_object_block.hh>

#include <triengine/utility/debug_utils.hh>

namespace triengine::renderer
{
    pcd_renderer::pcd_renderer()
    { }

    pcd_renderer::~pcd_renderer()
    {
        this->destroy_impl();
    }

    void pcd_renderer::create_impl(core::gl_context& glctx)
    {
        TRIENGINE_ASSERT(!this->is_created());
        this->set_creation_flag(true);

        glctx.make_context_current();

        _glctx = &glctx;

        //
        // Context Settings
        //

        const auto shader_ldr = glctx.get_shader_loader();

        // Create shader program
        // NOTE: Same shaders as vertex-shaded meshes (Phong and unlit). Only the draw call (GL_POINTS) differs.
        _lit_deferred_opaque_pass_shader
            .attach_vertex_shader({ shader_ldr->load("objects/phong_vtxshaded_deferred_geom_pass.vert")->c_str() })
            .attach_fragment_shader({ shader_ldr->load("objects/phong_vtxshaded_deferred_geom_pass.frag")->c_str() })
            .link();
        verify_camera_block(_lit_deferred_opaque_pass_shader);
        verify_phong_shaded_object_block(_lit_deferred_opaque_pass_shader);
        _lit_deferred_opaque_pass_records.emplace(kPhongShadedObjectBlockBindingPointIndex);

        _lit_forward_trans_pass_shader
            .attach_vertex_shader({ shader_ldr->load("objects/phong_vtxshaded_forward_trans_pass.vert")->c_str() })
            .attach_fragment_shader({ shader_ldr->load("objects/phong_vtxshaded_forward_trans_pass.frag")->c_str() })
            .link();
        verify_camera_block(_lit_forward_trans_pass_shader);
        verify_lighting_block(_lit_forward_trans_pass_shader);
        verify_mboit_block(_lit_forward_trans_pass_shader);
        verify_phong_shaded_object_block(_lit_forward_trans_pass_shader);
        _lit_forward_trans_pass_records.emplace(kPhongShadedObjectBlockBindingPointIndex);

        _unlit_forward_opaque_pass_shader
            .attach_vertex_shader({ shader_ldr->load("objects/unlit_vtxshaded_forward_opaque_pass.vert")->c_str() })
            .attach_fragment_shader({ shader_ldr->load("objects/unlit_vtxshaded_forward_opaque_pass.frag")->c_str() })
            .link();
        verify_camera_block(_unlit_forward_opaque_pass_shader);
        verify_lighting_block(_unlit_forward_opaque_pass_shader);
        verify_phong_shaded_object_block(_unlit_forward_opaque_pass_shader);
        _unlit_forward_opaque_pass_records.emplace(kPhongShadedObjectBlockBindingPointIndex);

        _unlit_forward_trans_pass_shader
            .attach_vertex_shader({ shader_ldr->load("objects/unlit_vtxshaded_forward_trans_pass.vert")->c_str() })
            .attach_fragment_shader({ shader_ldr->load("objects/unlit_vtxshaded_forward_trans_pass.frag")->c_str() })
            .link();
        verify_camera_block(_unlit_forward_trans_pass_shader);
        verify_lighting_block(_unlit_forward_trans_pass_shader);
        verify_mboit_block(_unlit_forward_trans_pass_shader);
        verify_phong_shaded_object_block(_unlit_forward_trans_pass_shader);
        _unlit_forward_trans_pass_records.emplace(kPhongShadedObjectBlockBindingPointIndex);
    }

    void pcd_renderer::destroy_impl()
    {
        if (this->is_created())
        {
            this->set_creation_flag(false);

            _lit_deferred_opaque_pass_shader.destroy();
            _lit_deferred_opaque_pass_records.reset();
            _lit_forward_trans_pass_shader.destroy();
            _lit_forward_trans_pass_records.reset();
            _unlit_forward_opaque_pass_shader.destroy();
            _unlit_forward_opaque_pass_records.reset();
            _unlit_forward_trans_pass_shader.destroy();
            _unlit_forward_trans_pass_records.reset();

            _glctx = nullptr;
        }
    }

    void pcd_renderer::set_pcd_point_size(float point_size)
    {
        _point_size = point_size;
    }

    void pcd_renderer::render_impl(
        const render_context& render_ctx,
        const std::list<std::shared_ptr<geometry::pcd_object>>& render_obj_list,
        pred_callback_type<geometry::pcd_object> const predicate,
        void* const predicate_userdata)
    {
        if (render_obj_list.empty()) {
            return;
        }

        // Enable depth testing
        //GLCall(::glEnable(GL_DEPTH_TEST));

        // Update point size
        // NOTE: Keep `GL_PROGRAM_POINT_SIZE` disabled. With it enabled, the size comes from `gl_PointSize`, which no shader writes (undefined).
        GLCall(::glPointSize(static_cast<GLfloat>(_point_size.value_or(1.0f/* default size */))));

        this->_render_objects(render_ctx, render_obj_list, geometry::lighting_mode::lit, predicate, predicate_userdata);
        this->_render_objects(render_ctx, render_obj_list, geometry::lighting_mode::unlit, predicate, predicate_userdata);
    }

    void pcd_renderer::_render_objects(
        const render_context& render_ctx,
        const std::list<std::shared_ptr<geometry::pcd_object>>& render_objects,
        const geometry::lighting_mode lighting_mode,
        pred_callback_type<geometry::pcd_object> const predicate,
        void* const predicate_userdata)
    {
        // Lit opaque points go into the G-buffer, unlit opaque points are drawn in the forward opaque pass,
        // and transparent points of either mode in the forward transparent pass (MBOIT).
        const bool lit = (lighting_mode == geometry::lighting_mode::lit);
        core::shader_program* draw_shader = nullptr;
        phong_shaded_object_storage_vector* object_records = nullptr;
        bool render_opaque = false; // true: render opaque objects, false: render transparent objects

        switch (render_ctx.curr_render_pass) {
        case render_pass_type::deferred_opaque_pass:
            if (!lit) {
                return;
            }
            draw_shader = &_lit_deferred_opaque_pass_shader;
            object_records = &*_lit_deferred_opaque_pass_records;
            render_opaque = true;
            break;
        case render_pass_type::forward_opaque_pass:
            if (lit) {
                return;
            }
            draw_shader = &_unlit_forward_opaque_pass_shader;
            object_records = &*_unlit_forward_opaque_pass_records;
            render_opaque = true;
            break;
        case render_pass_type::forward_transparent_pass:
            draw_shader = lit ? &_lit_forward_trans_pass_shader : &_unlit_forward_trans_pass_shader;
            object_records = lit ? &*_lit_forward_trans_pass_records : &*_unlit_forward_trans_pass_records;
            render_opaque = false;
            break;
        default:
            TRIENGINE_PANIC("%s(): Unsupported render pass type: %d"
                , __func__
                , static_cast<int>(render_ctx.curr_render_pass)
            );
        }

        draw_shader->use();

        // Write a record per draw and collect the draws
        object_records->clear();
        _draw_items.clear();

        auto gpu_rsrc_mgr = _glctx->get_gpu_resource_manager();
        for (const auto& object : render_objects)
        {
            if (object->is_opaque() != render_opaque) {
                continue;
            }

            if (!object->is_visible() || object->get_lighting_mode() != lighting_mode) {
                continue;
            }

            if (predicate && !predicate(*object, predicate_userdata)) {
                continue;
            }

            const auto object_gpu_rsrc = gpu_rsrc_mgr->get_pcd_geometry_resource(object);
            if (!object_gpu_rsrc) {
                continue;
            }

            // Update VAO (if needed)
            // NOTE: Update first, so the draw count is current and an empty object is skipped before its material is read.
            if (object->is_dirty()) {
                object_gpu_rsrc->update(object);
                object->clear_dirty();
            }

            if (object_gpu_rsrc->num_vertices == 0) {
                continue; // nothing to draw
            }

            TRIENGINE_ASSERT(!lit || object_gpu_rsrc->has_normals); // lighting needs normals

            const size_t record_index = object_records->push_back(
                make_phong_shaded_object_record(object->get_model(), object->material)
            );
            _draw_items.push_back(draw_item{
                object_gpu_rsrc->vao,
                object_gpu_rsrc->num_vertices,
                static_cast<uint32_t>(record_index),
            });
        } // for

        // Upload the records written above, before the draws that read them
        object_records->upload();
        object_records->bind();

        // Render pointcloud
        for (const draw_item& item : _draw_items)
        {
            GLCall(::glBindVertexArray(item.vao));
            // Draws like `glDrawArrays`, and also hands `baseinstance` to the shaders as `gl_BaseInstance`.
            // With one instance, that number is just the index of this object's record in `u_phongShadedObjects`.
            GLCall(::glDrawArraysInstancedBaseInstance(
                GL_POINTS,
                0/* GLint first */,
                item.vertex_count,
                1/* GLsizei instancecount */,
                item.record_index/* GLuint baseinstance */
            ));
            //GLCall(::glBindVertexArray(0)); // Unbind VAO (optional)
        } // for
    }

} // namespace
