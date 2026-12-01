#pragma once
#include <triengine/geometry/geometry_object_base.hh>
#include <triengine/utility/debug_utils.hh>

#include <vector>
#include <memory>

namespace triengine::geometry
{
    /// Part colors of `lineset_object::create_camera_frustum_gizmo()`.
    struct camera_frustum_gizmo_colors
    {
        color3_f32 frustum{ 1.00f, 0.62f, 0.05f }; /// near/far rectangles and side edges
        color3_f32 cone{ 1.00f, 0.16f, 0.12f };    /// camera center to near corners
        color3_f32 up{ 1.00f, 0.62f, 0.05f };      /// up marker
        color3_f32 target{ 0.62f, 0.62f, 0.64f };  /// optical axis
        color3_f32 cross{ 0.40f, 0.40f, 0.42f };   /// crosses on the rectangles
    };

    class lineset_object
        : public geometry_object_base
    {
    public:
        std::vector<vec3_f32> line_points; /// Points coordinates. (line vertices)
        std::vector<vec2_i32> line_indices;  /// Lines denoted by the index of points forming the line. (line indices)
        std::vector<color3_f32> line_colors; /// RGB colors of lines.

    private:
        void clone_impl(geometry_object_base& clone_dst) const override
        {
            auto& clone_to = dynamic_cast<std::decay_t<decltype(*this)>&>(clone_dst);
            clone_to.line_points = this->line_points;
            clone_to.line_indices = this->line_indices;
            clone_to.line_colors = this->line_colors;
            clone_to.set_visible(this->is_visible());
            clone_to.set_model(this->get_model());
            clone_to.mark_dirty();
        }

    public:
        lineset_object()
            : geometry_object_base{ geometry_object_type::lineset }
        {}

        std::shared_ptr<lineset_object> clone() const {
            auto cloned = std::make_shared<lineset_object>();
            this->clone_impl(*cloned);
            return cloned;
        }

        void clone_to(lineset_object& clone_dst) const {
            this->clone_impl(clone_dst);
        }

        void paint_uniform_color(const color3_f32& color) {
            line_colors.clear();
            line_colors.resize(line_points.size(), color);
            this->mark_dirty();
        }

        void apply_model_in_place() override {
            const mat4_f32& model_mat = this->get_model();
            for (vec3_f32& p : line_points) {
                p = (model_mat * p.homogeneous()).head<3>();
            }
            this->mark_dirty();
            this->set_model(math::mat4_identity<float>());
        }

        vec3_f32 get_min_bound() const override {
            return this->compute_min_bound(line_points);
        }

        vec3_f32 get_max_bound() const override {
            return this->compute_max_bound(line_points);
        }
        
        vec3_f32 get_center() const override {
            return this->compute_center(line_points);
        }

        /// Clears everything except the model and visibility.
        void clear() {
            line_points.clear();
            line_indices.clear();
            line_colors.clear();
            this->mark_dirty();
        }

    public:
        static void create_xz_plane(
            lineset_object& object/* out */,
            const float plane_size/* width and height; Unit: [m] */,
            const int num_of_grids
        );

        static std::shared_ptr<lineset_object> create_xz_plane(
            const float plane_size/* width and height; Unit: [m] */,
            const int num_of_grids)
        {
            auto new_object = std::make_shared<lineset_object>();
            create_xz_plane(*new_object, plane_size, num_of_grids);
            return new_object;
        }

        static void create_cube(
            lineset_object& object/* out */,
            const vec3_f32& cube_center,
            const vec3_f32& cube_size
        );

        static std::shared_ptr<lineset_object> create_cube(
            const vec3_f32& cube_center,
            const vec3_f32& cube_size)
        {
            auto new_object = std::make_shared<lineset_object>();
            create_cube(*new_object, cube_center, cube_size);
            return new_object;
        }

        /// Factory function to create a camera frustum gizmo.
        /// Frame: OpenCV camera (+X right, +Y down, +Z forward), camera center at the origin.
        /// \param fov_x_deg horizontal field of view. Unit: [deg]
        /// \param aspect_ratio image width / height.
        /// \param near_distance near plane distance. Unit: [m]
        /// \param far_distance far plane distance. Unit: [m]
        /// \param target_distance optical axis length; at least `far_distance`. Unit: [m]
        /// \param colors part colors.
        static void create_camera_frustum_gizmo(
            lineset_object& object/* out */,
            const float fov_x_deg,
            const float aspect_ratio,
            const float near_distance,
            const float far_distance,
            const float target_distance = 0.0f,
            const camera_frustum_gizmo_colors& colors = {}
        );

        static std::shared_ptr<lineset_object> create_camera_frustum_gizmo(
            const float fov_x_deg,
            const float aspect_ratio,
            const float near_distance,
            const float far_distance,
            const float target_distance = 0.0f,
            const camera_frustum_gizmo_colors& colors = {})
        {
            auto new_object = std::make_shared<lineset_object>();
            create_camera_frustum_gizmo(*new_object, fov_x_deg, aspect_ratio, near_distance, far_distance, target_distance, colors);
            return new_object;
        }

    }; // class

} // namespace