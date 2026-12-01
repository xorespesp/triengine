#include "lineset_object.hh"
#include <triengine/math/constants.hh>

#include <algorithm>
#include <array>
#include <cmath>
#include <initializer_list>

namespace triengine::geometry
{
    void lineset_object::create_xz_plane(
        lineset_object& object, 
        const float plane_size, 
        const int num_of_grids)
    {
        auto& points = object.line_points;
        auto& lines = object.line_indices;

        points.clear();
        points.reserve((num_of_grids + 1) * 2);

        lines.clear();
        lines.reserve(num_of_grids * 4);

        object.line_colors.clear();

        const float
            grid_interval = plane_size / static_cast<float>(num_of_grids),
            center_offset = plane_size / 2.0f;

        for (int row = 0; row <= num_of_grids; ++row) {
            for (int col = 0; col <= num_of_grids; ++col) {
                points.emplace_back(
                    /* x */static_cast<float>(col) * grid_interval - center_offset,
                    /* y */0.0f,
                    /* z */static_cast<float>(row) * grid_interval - center_offset
                );

                if (col < num_of_grids) {
                    lines.emplace_back(
                        row * (num_of_grids + 1) + col,
                        row * (num_of_grids + 1) + col + 1
                    );
                }

                if (row < num_of_grids) {
                    lines.emplace_back(
                        row * (num_of_grids + 1) + col,
                        (row + 1) * (num_of_grids + 1) + col
                    );
                }
            }
        }
        object.mark_dirty();
    }

    void lineset_object::create_cube(
        lineset_object& object,
        const vec3_f32& cube_center,
        const vec3_f32& cube_size)
    {
        const float
            cube_half_size_x = cube_size.x() * 0.5f,
            cube_half_size_y = cube_size.y() * 0.5f,
            cube_half_size_z = cube_size.z() * 0.5f;

        object.line_colors.clear();

        object.line_points = {
            // [index 0] front_top_left
            { (cube_center.x() - cube_half_size_x), (cube_center.y() + cube_half_size_y), (cube_center.z() - cube_half_size_z)},
            // [index 1] front_top_rght
            { (cube_center.x() + cube_half_size_x), (cube_center.y() + cube_half_size_y), (cube_center.z() - cube_half_size_z)},
            // [index 2] front_bottom_left
            { (cube_center.x() - cube_half_size_x), (cube_center.y() - cube_half_size_y), (cube_center.z() - cube_half_size_z)},
            // [index 3] front_bottom_rght
            { (cube_center.x() + cube_half_size_x), (cube_center.y() - cube_half_size_y), (cube_center.z() - cube_half_size_z)},
            // [index 4] back_top_left
            { (cube_center.x() - cube_half_size_x), (cube_center.y() + cube_half_size_y), (cube_center.z() + cube_half_size_z)},
            // [index 5] back_top_rght
            { (cube_center.x() + cube_half_size_x), (cube_center.y() + cube_half_size_y), (cube_center.z() + cube_half_size_z)},
            // [index 6] back_bottom_left
            { (cube_center.x() - cube_half_size_x), (cube_center.y() - cube_half_size_y), (cube_center.z() + cube_half_size_z)},
            // [index 7] back_bottom_rght
            { (cube_center.x() + cube_half_size_x), (cube_center.y() - cube_half_size_y), (cube_center.z() + cube_half_size_z)},
        };

        object.line_indices = {
            { 0, 1 },
            { 2, 3 },
            { 0, 2 },
            { 1, 3 },
            { 4, 5 },
            { 6, 7 },
            { 4, 6 },
            { 5, 7 },
            { 0, 4 },
            { 1, 5 },
            { 2, 6 },
            { 3, 7 }
        };

        object.mark_dirty();
    }

    void lineset_object::create_camera_frustum_gizmo(
        lineset_object& object,
        const float fov_x_deg,
        const float aspect_ratio,
        const float near_distance,
        const float far_distance,
        const float target_distance,
        const camera_frustum_gizmo_colors& colors)
    {
        TRIENGINE_ASSERT(0.0f < fov_x_deg && fov_x_deg < 180.0f);
        TRIENGINE_ASSERT(aspect_ratio > 0.0f);
        TRIENGINE_ASSERT(0.0f < near_distance && near_distance < far_distance);

        object.line_points.clear();
        object.line_indices.clear();
        object.line_colors.clear();

        constexpr size_t kNumLines = 4 * 4 + 3 + 1 + 4; // 4 per corner, up marker, axis, crosses
        object.line_points.reserve(kNumLines * 2);
        object.line_colors.reserve(kNumLines * 2);
        object.line_indices.reserve(kNumLines);

        const float
            tan_half_x = std::tan(math::deg2rad(fov_x_deg) * 0.5f),
            tan_half_y = tan_half_x / aspect_ratio;

        // Points are not shared between lines: a point has one color
        const auto add_line = [&object](const vec3_f32& from, const vec3_f32& to, const color3_f32& color) {
            const int base = static_cast<int>(object.line_points.size());
            object.line_points.push_back(from);
            object.line_points.push_back(to);
            object.line_colors.push_back(color);
            object.line_colors.push_back(color);
            object.line_indices.emplace_back(base, base + 1);
        };

        // (`x`, `y`) in [-1, 1] across the view at `distance`; image up is -Y
        const auto at = [tan_half_x, tan_half_y](const float distance, const float x, const float y) {
            return vec3_f32{ x * tan_half_x * distance, -y * tan_half_y * distance, distance };
        };

        static constexpr std::array<std::array<float, 2>, 4> kCorners{ {
            { -1.0f, -1.0f }, { 1.0f, -1.0f }, { 1.0f, 1.0f }, { -1.0f, 1.0f }
        } };

        const vec3_f32 center = vec3_f32::Zero();
        for (size_t i = 0; i < kCorners.size(); ++i) {
            const auto& a = kCorners[i];
            const auto& b = kCorners[(i + 1) % kCorners.size()];
            add_line(at(near_distance, a[0], a[1]), at(near_distance, b[0], b[1]), colors.frustum);
            add_line(at(far_distance, a[0], a[1]), at(far_distance, b[0], b[1]), colors.frustum);
            add_line(at(near_distance, a[0], a[1]), at(far_distance, a[0], a[1]), colors.frustum);
            add_line(center, at(near_distance, a[0], a[1]), colors.cone);
        }

        add_line(at(near_distance, 0.7f, 1.1f), at(near_distance, -0.7f, 1.1f), colors.up);
        add_line(at(near_distance, -0.7f, 1.1f), at(near_distance, 0.0f, 2.0f), colors.up);
        add_line(at(near_distance, 0.0f, 2.0f), at(near_distance, 0.7f, 1.1f), colors.up);

        add_line(center, at(std::max(target_distance, far_distance), 0.0f, 0.0f), colors.target);

        for (const float distance : { near_distance, far_distance }) {
            add_line(at(distance, -1.0f, 0.0f), at(distance, 1.0f, 0.0f), colors.cross);
            add_line(at(distance, 0.0f, -1.0f), at(distance, 0.0f, 1.0f), colors.cross);
        }
        object.mark_dirty();
    }

} // namespace