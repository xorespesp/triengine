#include "mesh_object.hh"
#include <triengine/math/constants.hh>
#include <triengine/utility/debug_utils.hh>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

namespace triengine::geometry
{
    /**
     * Refs:
     * https://github.com/isl-org/Open3D/blob/db00e339c1645440dea6951c2971ffa759934112/cpp/open3d/geometry/TriangleMeshFactory.cpp
     */

    std::shared_ptr<mesh_object> mesh_object::create_box(
        const float width,
        const float height,
        const float depth)
    {
        TRIENGINE_ASSERT(width > 0);
        TRIENGINE_ASSERT(height > 0);
        TRIENGINE_ASSERT(depth > 0);

        auto mesh = std::make_shared<mesh_object>();
        auto& vertex_positions = mesh->vertex_positions;
        auto& vertex_normals = mesh->vertex_normals;
        auto& triangle_indices = mesh->triangle_indices;

        // Normal vector for each plane of the box
        static const std::array<vec3_f32, 6> normals{
            vec3_f32{ 1.0f,  0.0f,  0.0f }, // right-plane
            vec3_f32{-1.0f,  0.0f,  0.0f }, // left-plane
            vec3_f32{ 0.0f,  1.0f,  0.0f }, // top-plane
            vec3_f32{ 0.0f, -1.0f,  0.0f }, // bottom-plane
            vec3_f32{ 0.0f,  0.0f,  1.0f }, // front-plane
            vec3_f32{ 0.0f,  0.0f, -1.0f }  // back-plane
        };

        // Create 8 corners of the box
        const float
            w = width * 0.5f,
            h = height * 0.5f,
            d = depth * 0.5f;

        vertex_positions.emplace_back(-w, -h, -d); vertex_normals.emplace_back(normals[1]);
        vertex_positions.emplace_back(-w, -h, d); vertex_normals.emplace_back(normals[1]);
        vertex_positions.emplace_back(-w, h, d); vertex_normals.emplace_back(normals[1]);
        vertex_positions.emplace_back(-w, h, -d); vertex_normals.emplace_back(normals[1]);

        vertex_positions.emplace_back(w, -h, -d); vertex_normals.emplace_back(normals[0]);
        vertex_positions.emplace_back(w, -h, d); vertex_normals.emplace_back(normals[0]);
        vertex_positions.emplace_back(w, h, d); vertex_normals.emplace_back(normals[0]);
        vertex_positions.emplace_back(w, h, -d); vertex_normals.emplace_back(normals[0]);

        vertex_positions.emplace_back(-w, h, -d); vertex_normals.emplace_back(normals[2]);
        vertex_positions.emplace_back(-w, h, d); vertex_normals.emplace_back(normals[2]);
        vertex_positions.emplace_back(w, h, d); vertex_normals.emplace_back(normals[2]);
        vertex_positions.emplace_back(w, h, -d); vertex_normals.emplace_back(normals[2]);

        vertex_positions.emplace_back(-w, -h, -d); vertex_normals.emplace_back(normals[3]);
        vertex_positions.emplace_back(-w, -h, d); vertex_normals.emplace_back(normals[3]);
        vertex_positions.emplace_back(w, -h, d); vertex_normals.emplace_back(normals[3]);
        vertex_positions.emplace_back(w, -h, -d); vertex_normals.emplace_back(normals[3]);

        vertex_positions.emplace_back(-w, -h, d); vertex_normals.emplace_back(normals[4]);
        vertex_positions.emplace_back(w, -h, d); vertex_normals.emplace_back(normals[4]);
        vertex_positions.emplace_back(w, h, d); vertex_normals.emplace_back(normals[4]);
        vertex_positions.emplace_back(-w, h, d); vertex_normals.emplace_back(normals[4]);

        vertex_positions.emplace_back(-w, -h, -d); vertex_normals.emplace_back(normals[5]);
        vertex_positions.emplace_back(w, -h, -d); vertex_normals.emplace_back(normals[5]);
        vertex_positions.emplace_back(w, h, -d); vertex_normals.emplace_back(normals[5]);
        vertex_positions.emplace_back(-w, h, -d); vertex_normals.emplace_back(normals[5]);

        // Create index array (6 planes, 2 triangles per plane, CCW from outside)
        triangle_indices = {
            vec3_i32{ 0,  1,  2 },  vec3_i32{ 0,  2,  3 },  // left-plane
            vec3_i32{ 4,  6,  5 },  vec3_i32{ 4,  7,  6 },  // right-plane
            vec3_i32{ 8,  9,  10 }, vec3_i32{ 8,  10, 11 }, // top-plane
            vec3_i32{ 12, 14, 13 }, vec3_i32{ 12, 15, 14 }, // bottom-plane
            vec3_i32{ 16, 17, 18 }, vec3_i32{ 16, 18, 19 }, // front-plane
            vec3_i32{ 20, 22, 21 }, vec3_i32{ 20, 23, 22 }  // back-plane
        };

        return mesh;
    }

    std::shared_ptr<mesh_object> mesh_object::create_sphere(
        const float radius,
        const int resolution)
    {
        TRIENGINE_ASSERT(radius > 0);
        TRIENGINE_ASSERT(resolution > 0);

        auto mesh = std::make_shared<mesh_object>();
        auto& vertex_positions = mesh->vertex_positions;
        auto& vertex_normals = mesh->vertex_normals;
        auto& triangle_indices = mesh->triangle_indices;

        const int sector_count = resolution * 2; // longitude, # of slices
        const int stack_count = resolution; // latitude, # of stacks
        const float sector_step = 2 * math::pi<float>() / sector_count;
        const float stack_step = math::pi<float>() / stack_count;
        const float radius_inv = 1.0f / radius; // normal

        float sector_angle = 0, stack_angle = 0;
        float x = 0.f, y = 0.f, z = 0.f, xy = 0.f;
        float nx = 0.f, ny = 0.f, nz = 0.f;

        for (int i = 0; i <= stack_count; ++i) {
            stack_angle = math::pi<float>() / 2 - i * stack_step; // starting from pi/2 to -pi/2
            xy = radius * std::cos(stack_angle); // r * cos(u)
            z = radius * std::sin(stack_angle); // r * sin(u)

            // add (sectorCount+1) vertices per stack
            for (int j = 0; j <= sector_count; ++j) {
                // A pole has one vertex per triangle, so no triangle would use the first top or the last bottom one
                if ((i == 0 && j == 0) || (i == stack_count && j == sector_count)) { continue; }

                sector_angle = j * sector_step; // starting from 0 to 2pi

                // vertex position
                x = xy * std::cos(sector_angle); // r * cos(u) * cos(v)
                y = xy * std::sin(sector_angle); // r * cos(u) * sin(v)

                // normalized vertex normal
                nx = x * radius_inv;
                ny = y * radius_inv;
                nz = z * radius_inv;

                vertex_positions.emplace_back(x, y, z);
                vertex_normals.emplace_back(nx, ny, nz);
            }
        } // for

        // indices
        //  k1--k1+1
        //  |  / |
        //  | /  |
        //  k2--k2+1
        int32_t k1 = 0, k2 = 0;
        for (int i = 0; i < stack_count; ++i) {
            k1 = i * (sector_count + 1) - 1; // beginning of current stack (one earlier, the top lacks its first vertex)
            k2 = k1 + sector_count + 1;      // beginning of next stack

            for (int j = 0; j < sector_count; ++j, ++k1, ++k2) {
                // 2 triangles per sector excluding 1st and last stacks
                if (i != 0) {
                    // (k1)---(k2)---(k1+1)
                    triangle_indices.emplace_back(k1, k2, k1 + 1);
                }

                if (i != (stack_count - 1)) {
                    // (k1+1)---(k2)---(k2+1)
                    triangle_indices.emplace_back(k1 + 1, k2, k2 + 1);
                }
            }
        } // for

        return mesh;
    }


    std::shared_ptr<mesh_object> mesh_object::create_cylinder(
        const float radius,
        const float height,
        const int resolution,
        const int split,
        const bool capped)
    {
        TRIENGINE_ASSERT(radius > 0);
        TRIENGINE_ASSERT(height > 0);
        TRIENGINE_ASSERT(resolution > 0);
        TRIENGINE_ASSERT(split > 0);

        auto mesh = std::make_shared<mesh_object>();
        auto& vertex_positions = mesh->vertex_positions;
        auto& vertex_normals = mesh->vertex_normals;
        auto& triangle_indices = mesh->triangle_indices;

        const int sector_count = resolution; // longitude, # of slices of the base circle

        // The side, then (if capped) each end as a center and a rim of its own;
        // the ends need their own vertices for the flat normal.
        const size_t num_vertices = static_cast<size_t>(split + 1) * (sector_count + 1) + (capped ? 2 * static_cast<size_t>(sector_count + 1) : 0);
        const size_t num_triangles = 2 * static_cast<size_t>(split) * sector_count + (capped ? 2 * static_cast<size_t>(sector_count) : 0);
        vertex_positions.reserve(num_vertices);
        vertex_normals.reserve(num_vertices);
        triangle_indices.reserve(num_triangles);

        const float sector_step = 2 * math::pi<float>() / sector_count;
        const float height_step = height / split; // height of each split segment
        const float base_radius_inv = 1.0f / radius;    // normal

        float sector_angle = 0;
        float x = 0.f, y = 0.f, z = 0.f;
        float nx = 0.f, ny = 0.f;

        // Generate vertices and normals for each level (split segments)
        for (int i = 0; i <= split; ++i) {
            z = -height / 2 + i * height_step; // current z level

            for (int j = 0; j <= sector_count; ++j) {
                sector_angle = j * sector_step; // starting from 0 to 2pi

                // vertex position
                x = radius * std::cos(sector_angle); // r * cos(v)
                y = radius * std::sin(sector_angle); // r * sin(v)

                // normalized vertex normal
                nx = x * base_radius_inv;
                ny = y * base_radius_inv;

                vertex_positions.emplace_back(x, y, z);
                vertex_normals.emplace_back(nx, ny, 0.0f);
            }
        }

        // Generate triangle indices for the sides of the cylinder (CCW from outside)
        for (int i = 0; i < split; ++i) {
            //  k2--k2+1   (next level, up)
            //  | \  |
            //  |  \ |
            //  k1--k1+1   (current level)
            uint32_t k1 = i * (sector_count + 1); // beginning of the current level
            uint32_t k2 = k1 + sector_count + 1;  // beginning of the next(up) level
            for (int j = 0; j < sector_count; ++j, ++k1, ++k2) {
                // (k1)---(k1+1)---(k2)
                triangle_indices.emplace_back(k1, k1 + 1, k2);

                // (k1+1)---(k2+1)---(k2)
                triangle_indices.emplace_back(k1 + 1, k2 + 1, k2);
            }
        }

        if (capped) {
            for (const float side : { -1.0f, 1.0f }) {
                const vec3_f32 normal{ 0.0f, 0.0f, side };
                const float end_z = side * height / 2;
                const int32_t center = static_cast<int32_t>(vertex_positions.size());
                vertex_positions.emplace_back(0.0f, 0.0f, end_z);
                vertex_normals.push_back(normal);
                for (int j = 0; j < sector_count; ++j) {
                    sector_angle = j * sector_step;
                    vertex_positions.emplace_back(radius * std::cos(sector_angle), radius * std::sin(sector_angle), end_z);
                    vertex_normals.push_back(normal);
                }
                // A fan, CCW from outside
                for (int j = 0; j < sector_count; ++j) {
                    const int32_t from = center + 1 + j;
                    const int32_t to = center + 1 + (j + 1) % sector_count;
                    if (side > 0.0f) {
                        triangle_indices.emplace_back(center, from, to);
                    } else {
                        triangle_indices.emplace_back(center, to, from);
                    }
                }
            }
        }

        TRIENGINE_ASSERT(vertex_positions.size() == num_vertices && triangle_indices.size() == num_triangles);
        return mesh;
    }

    std::shared_ptr<mesh_object> mesh_object::create_cone(
        const float base_radius,
        const float height,
        const int resolution,
        const int split)
    {
        TRIENGINE_ASSERT(base_radius > 0);
        TRIENGINE_ASSERT(height > 0);
        TRIENGINE_ASSERT(resolution > 0);
        TRIENGINE_ASSERT(split > 0);

        std::vector<vec3_f32> tmp_vertex_positions; {
            tmp_vertex_positions.resize(resolution * split + 2);
            tmp_vertex_positions[0] = vec3_f32(0.0f, 0.0f, 0.0f); // bottom base center vertex
            tmp_vertex_positions[1] = vec3_f32(0.0f, 0.0f, static_cast<float>(height)); // top vertex
            const double step = math::pi<double>() * 2.0 / static_cast<double>(resolution);
            const double h_step = height / static_cast<double>(split);
            const double r_step = base_radius / static_cast<double>(split);
            for (int i = 0; i < split; ++i) {
                const int base_index = 2 + resolution * i; // start index of each rings
                const double r = r_step * (split - i);
                for (int j = 0; j < resolution; ++j) {
                    const double theta = step * j;
                    tmp_vertex_positions[base_index + j] = vec3_f32(
                        static_cast<float>(std::cos(theta) * r),
                        static_cast<float>(std::sin(theta) * r),
                        static_cast<float>(h_step * i)
                    );
                }
            }
        }

        std::vector<vec3_i32> tmp_triangle_indices; {
            tmp_triangle_indices.reserve(split * resolution);

            for (int j = 0; j < resolution; ++j) {
                const int j1 = (j + 1) % resolution;
                // create bottom-surfase triangles (cone's base surface) 
                int base_index = 2;
                tmp_triangle_indices.emplace_back(0, base_index + j1, base_index + j);

                // create top-surface triangles (top segment of cone's conical surface)
                base_index = 2 + resolution * (split - 1);
                tmp_triangle_indices.emplace_back(1, base_index + j, base_index + j1);
            }

            // create side-surface triagnles (cone's conical surface other than top-segment)
            for (int i = 0; i < split - 1; ++i) {
                const int base_index1 = 2 + resolution * i;
                const int base_index2 = base_index1 + resolution;
                for (int j = 0; j < resolution; ++j) {
                    const int j1 = (j + 1) % resolution;
                    tmp_triangle_indices.emplace_back(base_index2 + j1, base_index1 + j, base_index1 + j1);
                    tmp_triangle_indices.emplace_back(base_index2 + j1, base_index2 + j, base_index1 + j);
                }
            }
        }

        auto mesh = std::make_shared<mesh_object>(); {
            auto& vertex_positions = mesh->vertex_positions;
            auto& vertex_normals = mesh->vertex_normals;
            auto& triangle_indices = mesh->triangle_indices;

            vertex_positions.reserve(tmp_triangle_indices.size() * 3);
            vertex_normals.reserve(tmp_triangle_indices.size() * 3);
            triangle_indices.reserve(tmp_triangle_indices.size());

            for (const vec3_i32& triangle_indice : tmp_triangle_indices)
            {
                const vec3_f32
                    & p0 = tmp_vertex_positions[triangle_indice[0]],
                    & p1 = tmp_vertex_positions[triangle_indice[1]],
                    & p2 = tmp_vertex_positions[triangle_indice[2]];

                const vec3_f32
                    new_triangle_face_normal = (p1 - p0).cross(p2 - p0).normalized();

                const size_t
                    new_triangle_begin_index = vertex_positions.size();

                // NOTE: 각각의 측면 삼각형을 위한 독립 정점을 중복해서 추가 (for flat shading)
                vertex_positions.push_back(p0);
                vertex_positions.push_back(p1);
                vertex_positions.push_back(p2);

                // NOTE: 각 정점에 동일한 face normal을 중복해서 추가 (for flat shading)
                vertex_normals.push_back(new_triangle_face_normal);
                vertex_normals.push_back(new_triangle_face_normal);
                vertex_normals.push_back(new_triangle_face_normal);

                triangle_indices.emplace_back(
                    static_cast<int>(new_triangle_begin_index),
                    static_cast<int>(new_triangle_begin_index + 1),
                    static_cast<int>(new_triangle_begin_index + 2)
                );
            }
        }

        return mesh;
    }

    std::shared_ptr<mesh_object> mesh_object::create_frustum(
        const float base_radius, 
        const float top_radius, 
        const float height,
        const int resolution, 
        const int split)
    {
        TRIENGINE_ASSERT(base_radius > 0);
        TRIENGINE_ASSERT(top_radius > 0);
        TRIENGINE_ASSERT(height > 0);
        TRIENGINE_ASSERT(resolution > 0);
        TRIENGINE_ASSERT(split > 0);

        std::vector<vec3_f32> tmp_vertex_positions; {
            // Total vertices: bottom center(1) + top center(1) + rings((split+1)*resolution)
            tmp_vertex_positions.resize(2 + (split + 1) * resolution);
            tmp_vertex_positions[0] = vec3_f32(0.0f, 0.0f, 0.0f); // bottom center vertex
            tmp_vertex_positions[1] = vec3_f32(0.0f, 0.0f, height); // top center vertex

            const double step = math::pi<double>() * 2.0 / static_cast<double>(resolution);
            const double h_step = height / static_cast<double>(split);
            // For each ring(0) ... ring(split): (total `split+1` rings)
            for (int i = 0; i <= split; ++i) {
                const int base_index = 2 + resolution * i; // start index of each rings
                const double r = base_radius + (top_radius - base_radius) * (static_cast<double>(i) / split);
                for (int j = 0; j < resolution; ++j) {
                    const double theta = step * j;
                    tmp_vertex_positions[base_index + j] = vec3_f32(
                        static_cast<float>(std::cos(theta) * r),
                        static_cast<float>(std::sin(theta) * r),
                        static_cast<float>(h_step * i)
                    );
                }
            }
        }

        std::vector<vec3_i32> tmp_triangle_indices; {
            tmp_triangle_indices.reserve((2 + split) * resolution);

            // create bottom face
            // bottom center: index 0
            // bottom ring: index [2, 2+resolution-1]
            for (int j = 0; j < resolution; ++j) {
                const int j1 = (j + 1) % resolution;
                const int base_index = 2;
                tmp_triangle_indices.emplace_back(0, base_index + j1, base_index + j);
            }

            // create top face
            // top center: index 1
            // top ring: index [2 + resolution*split, 2 + resolution*split + resolution - 1]
            {
                const int top_ring_base = 2 + resolution * split;
                for (int j = 0; j < resolution; ++j) {
                    const int j1 = (j + 1) % resolution;
                    tmp_triangle_indices.emplace_back(1, top_ring_base + j, top_ring_base + j1);
                }
            }

            // create side faces
            // Connect each pair of rings to form quads, then split them into two triangles.
            // connect ring(`i`) and ring(`i+1`)
            // range of `i`: `0/*bottom ring*/ <= i < split/*top ring*/`
            // num of side faces: `split`
            for (int i = 0; i < split; ++i) {
                const int base_index1 = 2 + resolution * i;
                const int base_index2 = base_index1 + resolution;
                for (int j = 0; j < resolution; ++j) {
                    const int j1 = (j + 1) % resolution;
                    // Each quad formed by vertices (base1+j, base1+j1, base2+j, base2+j1)
                    // Split into two triangles:
                    //   (base1+j, base2+j1, base2+j)
                    //   (base1+j, base1+j1, base2+j1)
                    tmp_triangle_indices.emplace_back(base_index1 + j, base_index2 + j1, base_index2 + j);
                    tmp_triangle_indices.emplace_back(base_index1 + j, base_index1 + j1, base_index2 + j1);
                }
            }
        }

        auto mesh = std::make_shared<mesh_object>();
        {
            auto& vertex_positions = mesh->vertex_positions;
            auto& vertex_normals = mesh->vertex_normals;
            auto& triangle_indices = mesh->triangle_indices;

            vertex_positions.reserve(tmp_triangle_indices.size() * 3);
            vertex_normals.reserve(tmp_triangle_indices.size() * 3);
            triangle_indices.reserve(tmp_triangle_indices.size());

            for (const vec3_i32& triangle_indice : tmp_triangle_indices)
            {
                const vec3_f32
                    & p0 = tmp_vertex_positions[triangle_indice[0]],
                    & p1 = tmp_vertex_positions[triangle_indice[1]],
                    & p2 = tmp_vertex_positions[triangle_indice[2]];

                const vec3_f32 
                    new_triangle_face_normal = (p1 - p0).cross(p2 - p0).normalized();

                const size_t 
                    new_triangle_begin_index = vertex_positions.size();

                // NOTE: 각각의 측면 삼각형을 위한 독립 정점을 중복해서 추가 (for flat shading)
                vertex_positions.push_back(p0);
                vertex_positions.push_back(p1);
                vertex_positions.push_back(p2);

                // NOTE: 각 정점에 동일한 face normal을 중복해서 추가 (for flat shading)
                vertex_normals.push_back(new_triangle_face_normal);
                vertex_normals.push_back(new_triangle_face_normal);
                vertex_normals.push_back(new_triangle_face_normal);

                triangle_indices.emplace_back(
                    static_cast<int>(new_triangle_begin_index),
                    static_cast<int>(new_triangle_begin_index + 1),
                    static_cast<int>(new_triangle_begin_index + 2)
                );
            }
        }

        return mesh;
    }

    std::shared_ptr<mesh_object> mesh_object::create_bifrustum(
        const float middle_radius, 
        const float bottom_cap_radius, 
        const float top_cap_radius, 
        const float height, 
        const float height_ratio_bottom, 
        const int resolution, 
        const int split_bottom,
        const int split_top)
    {
        TRIENGINE_ASSERT(middle_radius > 0.0f);
        TRIENGINE_ASSERT(bottom_cap_radius > 0.0f);
        TRIENGINE_ASSERT(top_cap_radius > 0.0f);
        TRIENGINE_ASSERT(height > 0.0f);
        TRIENGINE_ASSERT(height_ratio_bottom >= 0.0f && height_ratio_bottom <= 1.0f);
        TRIENGINE_ASSERT(resolution >= 3); // Minimum for a prism shape
        TRIENGINE_ASSERT(split_bottom >= 0);
        TRIENGINE_ASSERT(split_top >= 0);

        const float h_total = height;
        const float h_bottom_frustum = h_total * height_ratio_bottom;
        const float h_top_frustum = h_total * (1.0f - height_ratio_bottom);

        const float z_bottom_abs = -h_total * 0.5f;
        const float z_middle_plane = z_bottom_abs + h_bottom_frustum;
        const float z_top_abs = h_total * 0.5f;

        std::vector<vec3_f32> tmp_vertex_positions;
        {
            // Total rings = (split_bottom segments + split_top segments + 1 base ring)
            const int num_rings_on_height = split_bottom + split_top + 1;
            // Total vertices: bottom center(1) + top center(1) + rings (num_rings_on_height * resolution)
            tmp_vertex_positions.resize(2 + num_rings_on_height * resolution);

            tmp_vertex_positions[0] = vec3_f32{ 0.0f, 0.0f, z_bottom_abs }; // Bottom center vertex
            tmp_vertex_positions[1] = vec3_f32{ 0.0f, 0.0f, z_top_abs };    // Top center vertex

            const double angle_step = math::pi<double>() * 2.0 / static_cast<double>(resolution);

            // Generate vertices for each ring (`s` is the ring index)
            for (int s = 0; s <= (split_bottom + split_top); ++s)
            {
                const int current_ring_base_idx = 2 + s * resolution;
                float current_z_coord;
                float current_ring_radius;

                if (s <= split_bottom) { // Ring is in the bottom frustum part or is the middle ring
                    // t_interp_bottom: 0.0 at bottom cap, 1.0 at middle plane
                    const float t_interp_bottom = (split_bottom == 0) ? 1.0f : static_cast<float>(s) / static_cast<float>(split_bottom);

                    current_z_coord = z_bottom_abs + h_bottom_frustum * t_interp_bottom;
                    current_ring_radius = bottom_cap_radius + (middle_radius - bottom_cap_radius) * t_interp_bottom;

                    // Clamp Z in case of h_bottom_frustum being zero (prevents potential float inaccuracies pushing it beyond z_middle_plane)
                    if (h_bottom_frustum == 0.0f) { current_z_coord = z_bottom_abs; }
                } else { // Ring is in the top frustum part (and s > split_bottom)
                    // t_interp_top: 0.0 at middle plane (effectively, for this segment), 1.0 at top cap
                    // (s - split_bottom) ranges from 1 to split_top
                    const float t_interp_top = (split_top == 0) ? 1.0f : static_cast<float>(s - split_bottom) / static_cast<float>(split_top);

                    current_z_coord = z_middle_plane + h_top_frustum * t_interp_top;
                    current_ring_radius = middle_radius + (top_cap_radius - middle_radius) * t_interp_top;

                    // Clamp Z in case of h_top_frustum being zero
                    if (h_top_frustum == 0.0f) { current_z_coord = z_middle_plane; }
                    // Ensure the very last ring is exactly at z_top_abs
                    if (s == split_bottom + split_top) { current_z_coord = z_top_abs; }
                }

                // Special case: if total height is 0 (should be caught by assert, but for robustness)
                // or if a segment height is 0, the radius logic might need guard for split_x == 0.
                // The (split_x == 0) ? 1.0f : ... handles this by taking the "end" radius of that segment.

                for (int j = 0; j < resolution; ++j) {
                    const double theta = angle_step * j;
                    tmp_vertex_positions[current_ring_base_idx + j] = vec3_f32{
                        static_cast<float>(std::cos(theta) * current_ring_radius),
                        static_cast<float>(std::sin(theta) * current_ring_radius),
                        current_z_coord
                    };
                }
            }
        }

        std::vector<vec3_i32> tmp_triangle_indices;
        {
            const int total_z_segments = split_bottom + split_top;
            // Reserve space: bottom_cap (res) + top_cap (res) + sides (total_z_segments * res * 2)
            tmp_triangle_indices.reserve(resolution * 2 + total_z_segments * resolution * 2);

            // Create bottom face (connects bottom center to the first ring, s=0)
            // Bottom center: index 0
            // First ring (s=0): indices [2, 2 + resolution - 1]
            const int first_ring_vtx_start_idx = 2;
            for (int j = 0; j < resolution; ++j) {
                const int j1 = (j + 1) % resolution;
                // Ensure counter-clockwise winding when viewed from outside (bottom, -Z direction)
                tmp_triangle_indices.emplace_back(0,
                    first_ring_vtx_start_idx + j1,
                    first_ring_vtx_start_idx + j);
            }

            // Create top face (connects top center to the last ring)
            // Top center: index 1
            // Last ring (s = split_bottom + split_top):
            const int last_ring_s_idx = split_bottom + split_top;
            const int last_ring_vtx_start_idx = 2 + last_ring_s_idx * resolution;
            for (int j = 0; j < resolution; ++j) {
                const int j1 = (j + 1) % resolution;
                // Ensure counter-clockwise winding when viewed from outside (top, +Z direction)
                tmp_triangle_indices.emplace_back(1,
                    last_ring_vtx_start_idx + j,
                    last_ring_vtx_start_idx + j1);
            }

            // Create side faces
            // Connect ring(s) and ring(s+1)
            // Loop s from 0 to total_z_segments - 1
            if (total_z_segments > 0) { // Only create side faces if there's at least one segment along Z
                for (int s = 0; s < total_z_segments; ++s) {
                    const int ring1_vtx_start_idx = 2 + s * resolution;
                    const int ring2_vtx_start_idx = ring1_vtx_start_idx + resolution;
                    for (int j = 0; j < resolution; ++j) {
                        const int j1 = (j + 1) % resolution;

                        const int v0 = ring1_vtx_start_idx + j;
                        const int v1 = ring1_vtx_start_idx + j1;
                        const int v2 = ring2_vtx_start_idx + j;
                        const int v3 = ring2_vtx_start_idx + j1;

                        // Split quad (v0,v1,v3,v2) into two triangles (v0,v3,v2) and (v0,v1,v3)
                        // To maintain CCW order from outside:
                        tmp_triangle_indices.emplace_back(v0, v3, v2);
                        tmp_triangle_indices.emplace_back(v0, v1, v3);
                    }
                }
            }
        }

        auto mesh = std::make_shared<mesh_object>();
        {
            // This part implements flat shading by duplicating vertices for each triangle face.
            // Performance consideration: This increases vertex count significantly but is simple for flat shading.
            // For smooth shading, vertices would be shared, and normals averaged or calculated differently.

            auto& vertex_positions = mesh->vertex_positions;
            auto& vertex_normals = mesh->vertex_normals;
            auto& triangle_indices = mesh->triangle_indices;

            vertex_positions.reserve(tmp_triangle_indices.size() * 3);
            vertex_normals.reserve(tmp_triangle_indices.size() * 3);
            triangle_indices.reserve(tmp_triangle_indices.size());

            for (const vec3_i32& tri_idx_map : tmp_triangle_indices)
            {
                const vec3_f32& p0 = tmp_vertex_positions[tri_idx_map[0]];
                const vec3_f32& p1 = tmp_vertex_positions[tri_idx_map[1]];
                const vec3_f32& p2 = tmp_vertex_positions[tri_idx_map[2]];

                const vec3_f32 edge1 = p1 - p0;
                const vec3_f32 edge2 = p2 - p0;
                const vec3_f32 new_triangle_face_normal = edge1.cross(edge2).normalized();

                const size_t new_triangle_begin_index = vertex_positions.size();

                // NOTE: 각각의 측면 삼각형을 위한 독립 정점을 중복해서 추가 (for flat shading)
                vertex_positions.push_back(p0);
                vertex_positions.push_back(p1);
                vertex_positions.push_back(p2);

                // NOTE: 각 정점에 동일한 face normal을 중복해서 추가 (for flat shading)
                vertex_normals.push_back(new_triangle_face_normal);
                vertex_normals.push_back(new_triangle_face_normal);
                vertex_normals.push_back(new_triangle_face_normal);

                triangle_indices.emplace_back(
                    static_cast<int>(new_triangle_begin_index),
                    static_cast<int>(new_triangle_begin_index + 1),
                    static_cast<int>(new_triangle_begin_index + 2)
                );
            }
        }
        return mesh;
    }

    std::shared_ptr<mesh_object> mesh_object::create_arrow(
        const float cylinder_radius, 
        const float cone_radius, 
        const float cylinder_height, 
        const float cone_height, 
        const int resolution, 
        const int cylinder_split, 
        const int cone_split)
    {
        TRIENGINE_ASSERT(cylinder_radius > 0);
        TRIENGINE_ASSERT(cone_radius > 0);
        TRIENGINE_ASSERT(cylinder_height > 0);
        TRIENGINE_ASSERT(cone_height > 0);
        TRIENGINE_ASSERT(resolution > 0);
        TRIENGINE_ASSERT(cylinder_split > 0);
        TRIENGINE_ASSERT(cone_split > 0);

        auto mesh_frame = create_cylinder(
            cylinder_radius, 
            cylinder_height,
            resolution, 
            cylinder_split
        );
        mesh_frame->set_translation(vec3_f32(0.0f, 0.0f, cylinder_height * 0.5f));
        mesh_frame->apply_model_in_place();

        auto mesh_cone = create_cone(
            cone_radius, 
            cone_height, 
            resolution, 
            cone_split
        );
        mesh_cone->set_translation(vec3_f32(0.0f, 0.0f, cylinder_height));
        *mesh_frame += *mesh_cone;

        return mesh_frame;
    }

    std::shared_ptr<mesh_object> mesh_object::create_coordinate_frame(
        const float size,
        const vec3_f32 origin_point)
    {
        constexpr float
            kCylinderRadiusScale = 0.035f,
            kCylinderHeightScale = 0.8f,
            kConeRadiusScale = 0.06f,
            kConeHeightScale = 0.2f,
            kSphereRadiusScale = 0.06f;

        constexpr int
            kSphereResolution = 15,
            kArrowResolution = 20;

        constexpr int
            kArrowCylinderSplit = 1,
            kArrowConeSplit = 1;

        const float
            cylinder_radius = size * kCylinderRadiusScale,
            cylinder_height = size * kCylinderHeightScale,
            cone_radius = size * kConeRadiusScale,
            cone_height = size * kConeHeightScale,
            sphere_radius = size * kSphereRadiusScale;

        auto mesh_frame = create_sphere(sphere_radius, kSphereResolution);
        mesh_frame->paint_uniform_color(color3_f32(0.5f, 0.5f, 0.5f));

        std::shared_ptr<mesh_object> mesh_arrow;

        // X-Axis
        mesh_arrow = create_arrow(
            cylinder_radius, cone_radius, 
            cylinder_height, cone_height, 
            kArrowResolution, kArrowCylinderSplit, kArrowConeSplit);
        mesh_arrow->paint_uniform_color(color3_f32(1.0f, 0.0f, 0.0f)); // R
        mesh_arrow->set_rotation(math::mat3_rotation_y_LH(math::deg2rad(-90.0f))); // rotate along y-axis
        *mesh_frame += *mesh_arrow;

        // Y-Axis
        mesh_arrow = create_arrow(
            cylinder_radius, cone_radius, 
            cylinder_height, cone_height, 
            kArrowResolution, kArrowCylinderSplit, kArrowConeSplit);
        mesh_arrow->paint_uniform_color(color3_f32(0.0f, 1.0f, 0.0f)); // G
        mesh_arrow->set_rotation(math::mat3_rotation_x_LH(math::deg2rad(90.0f))); // rotate along x-axis
        *mesh_frame += *mesh_arrow;

        // Z-Axis
        mesh_arrow = create_arrow(
            cylinder_radius, cone_radius, 
            cylinder_height, cone_height, 
            kArrowResolution, kArrowCylinderSplit, kArrowConeSplit);
        mesh_arrow->paint_uniform_color(color3_f32(0.0f, 0.0f, 1.0f)); // B
        *mesh_frame += *mesh_arrow;

        mesh_frame->set_translation(origin_point);
        return mesh_frame;
    }

    namespace
    {
        // Unit-size camera gizmo, built once: `mesh_object::create_camera_gizmo()` only scales and colors it.
        struct camera_gizmo_shape
        {
            enum part_type : uint8_t { body, reels, lens, accent, edge, num_parts };

            std::vector<vec3_f32> positions;
            std::vector<vec3_f32> normals; // if `compute_normals`
            std::vector<uint8_t> parts;    // `part_type` per vertex
            std::vector<float> shades;     // baked shade per vertex, if not `compute_normals`
            std::vector<vec3_i32> triangles;
        };

        camera_gizmo_shape build_camera_gizmo_shape(const bool compute_normals)
        {
            static constexpr float kBorder = 0.02f; // face border width, in body lengths
            constexpr size_t kNumVertices = 936, kNumTriangles = 876; // of the finished shape

            camera_gizmo_shape shape;
            shape.positions.reserve(kNumVertices);
            shape.parts.reserve(kNumVertices);
            if (compute_normals) { shape.normals.reserve(kNumVertices); }
            else { shape.shades.reserve(kNumVertices); }
            shape.triangles.reserve(kNumTriangles);

            uint8_t face_part = camera_gizmo_shape::body; // part that what is added next belongs to

            // Baked shade: a fixed light above the camera (up is -Y). Borders are not shaded.
            const vec3_f32 light = vec3_f32{ 0.30f, -0.85f, 0.42f }.normalized();
            const auto add_vertex = [&](const vec3_f32& position, const vec3_f32& normal, const bool on_border) {
                shape.positions.push_back(position);
                shape.parts.push_back(on_border ? camera_gizmo_shape::edge : face_part);
                if (compute_normals) { shape.normals.push_back(normal); }
                else { shape.shades.push_back(on_border ? 1.0f : std::clamp(0.68f + 0.32f * normal.dot(light), 0.40f, 1.0f)); }
                return static_cast<int>(shape.positions.size()) - 1;
            };

            const auto add_triangle = [&](const int a, const int b, const int c, const bool flip) {
                if (flip) { shape.triangles.emplace_back(a, c, b); }
                else { shape.triangles.emplace_back(a, b, c); }
            };

            // Flat face facing away from `inside`: an inset face plus a border
            const auto add_quad = [&](const std::array<vec3_f32, 4>& corners, const vec3_f32& inside) {
                const vec3_f32 middle = 0.25f * (corners[0] + corners[1] + corners[2] + corners[3]);
                vec3_f32 normal = (corners[1] - corners[0]).cross(corners[3] - corners[0]).normalized();
                const bool flip = normal.dot(middle - inside) < 0.0f; // corners wind the other way
                if (flip) { normal = -normal; }

                std::array<int, 4> face, outer, rim;
                for (size_t i = 0; i < 4; ++i) {
                    // Inset both edges meeting at this corner
                    const vec3_f32& v = corners[i];
                    vec3_f32 in1 = normal.cross((v - corners[(i + 3) % 4]).normalized());
                    vec3_f32 in2 = normal.cross((corners[(i + 1) % 4] - v).normalized());
                    if (in1.dot(middle - v) < 0.0f) { in1 = -in1; }
                    if (in2.dot(middle - v) < 0.0f) { in2 = -in2; }
                    const vec3_f32 inner = v + (in1 + in2) * (kBorder / (1.0f + in1.dot(in2)));

                    face[i] = add_vertex(inner, normal, false);
                    outer[i] = add_vertex(v, normal, true);
                    rim[i] = add_vertex(inner, normal, true);
                }

                add_triangle(face[0], face[1], face[2], flip);
                add_triangle(face[0], face[2], face[3], flip);
                for (size_t i = 0; i < 4; ++i) {
                    const size_t j = (i + 1) % 4;
                    add_triangle(outer[i], outer[j], rim[j], flip);
                    add_triangle(outer[i], rim[j], rim[i], flip);
                }
            };

            // Surface of revolution of a profile of (radius, position along the axis) points.
            // `place` maps a profile point at an angle into the camera frame, as a point or a direction.
            // Winding assumes `place` is right-handed in (radius, angle, along).
            enum segment_type : uint8_t
            {
                plain,        // one strip in the face color
                border_start, // plus a border at its first point
                border_end,   // plus a border at its last point
                all_border,   // one strip in the edge color
                hidden        // not drawn: inside another part
            };
            struct profile_point_t
            {
                float radius, along;
                segment_type segment; // from this point to the next
            };
            const auto add_turned = [&](const int resolution, const std::vector<profile_point_t>& profile, const auto& place) {
                float twice_area = 0.0f; // sign: winding of the profile
                for (size_t i = 0; i < profile.size(); ++i) {
                    const profile_point_t& p = profile[i];
                    const profile_point_t& q = profile[(i + 1) % profile.size()];
                    twice_area += p.radius * q.along - q.radius * p.along;
                }
                const bool flip = twice_area < 0.0f;

                const auto add_strip = [&](
                    const float r0, const float along0, const float r1, const float along1,
                    const float normal_radius, const float normal_along, const bool on_border)
                {
                    const int base = static_cast<int>(shape.positions.size());
                    for (int j = 0; j < resolution; ++j) {
                        const float angle = 2.0f * math::pi<float>() * static_cast<float>(j) / static_cast<float>(resolution);
                        const vec3_f32 normal = place(normal_radius, normal_along, angle, false);
                        add_vertex(place(r0, along0, angle, true), normal, on_border);
                        add_vertex(place(r1, along1, angle, true), normal, on_border);
                    }
                    for (int j = 0; j < resolution; ++j) {
                        const int from = base + j * 2, to = from + 1;
                        const int next_from = base + ((j + 1) % resolution) * 2, next_to = next_from + 1;
                        if (r1 > 0.0f) { add_triangle(from, next_to, to, flip); }
                        if (r0 > 0.0f) { add_triangle(from, next_from, next_to, flip); }
                    }
                };

                for (size_t i = 0; i < profile.size(); ++i) {
                    const profile_point_t& p = profile[i];
                    const profile_point_t& q = profile[(i + 1) % profile.size()];
                    if (p.segment == hidden) { continue; }

                    // Outward normal of this segment
                    float normal_radius = q.along - p.along, normal_along = p.radius - q.radius;
                    if (flip) {
                        normal_radius = -normal_radius;
                        normal_along = -normal_along;
                    }
                    const float length = std::hypot(normal_radius, normal_along);
                    normal_radius /= length;
                    normal_along /= length;

                    // Where the border, if any, meets the face
                    const float cut = (p.segment == border_start) ? kBorder / length : (p.segment == border_end) ? 1.0f - kBorder / length : 0.0f;
                    const float cut_radius = p.radius + (q.radius - p.radius) * cut, cut_along = p.along + (q.along - p.along) * cut;
                    switch (p.segment) {
                    case border_start:
                        add_strip(p.radius, p.along, cut_radius, cut_along, normal_radius, normal_along, true);
                        add_strip(cut_radius, cut_along, q.radius, q.along, normal_radius, normal_along, false);
                        break;
                    case border_end:
                        add_strip(p.radius, p.along, cut_radius, cut_along, normal_radius, normal_along, false);
                        add_strip(cut_radius, cut_along, q.radius, q.along, normal_radius, normal_along, true);
                        break;
                    default:
                        add_strip(p.radius, p.along, q.radius, q.along, normal_radius, normal_along, p.segment == all_border);
                        break;
                    }
                }
            };

            const auto around_z = [](const float radius, const float along, const float angle, const bool /*is_point*/) {
                return vec3_f32{ radius * std::cos(angle), radius * std::sin(angle), along };
            };

            // Reel around an axis across the camera through (`y`, `z`)
            const auto add_reel = [&](const float y, const float z, const float radius, const float half_width) {
                const auto around_x = [y, z](const float r, const float along, const float angle, const bool is_point) {
                    const vec3_f32 turned{ along, r * std::cos(angle), r * std::sin(angle) };
                    return is_point ? vec3_f32{ turned + vec3_f32{ 0.0f, y, z } } : turned;
                };
                constexpr float kFlange = 0.025f, kHubOut = 0.03f;
                const float core = radius * 0.72f, hub = radius * 0.26f;

                face_part = camera_gizmo_shape::reels;
                add_turned(16, {
                    { hub, -half_width, border_end },             // flange, outer face
                    { radius, -half_width, all_border },          // rim
                    { radius, -half_width + kFlange, plain },     // inner face
                    { core, -half_width + kFlange, plain },       // core
                    { core, half_width - kFlange, plain },        // other flange, inner face
                    { radius, half_width - kFlange, all_border }, // rim
                    { radius, half_width, border_start },         // outer face
                    { hub, half_width, hidden },                  // under the hub
                }, around_x);

                face_part = camera_gizmo_shape::lens;
                add_turned(8, {
                    { 0.0f, -half_width - kHubOut, plain },
                    { hub, -half_width - kHubOut, plain },
                    { hub, half_width + kHubOut, plain },
                    { 0.0f, half_width + kHubOut, hidden },
                }, around_x);
            };

            // Up is -Y.
            constexpr float
                kLensLength = 0.42f,
                kBodyHalfWidth = 0.26f,
                kBodyHalfHeight = 0.30f,
                kOpenRadius = 0.25f, // lens opening
                kRingLength = 0.08f, // depth of the ring around the opening
                kRing = 0.06f;       // its thickness

            {
                const float z0 = -kLensLength - 1.0f, z1 = -kLensLength;
                const std::array<vec3_f32, 4>
                    back{ { { -kBodyHalfWidth, -kBodyHalfHeight, z0 }, { kBodyHalfWidth, -kBodyHalfHeight, z0 },
                            { kBodyHalfWidth, kBodyHalfHeight, z0 }, { -kBodyHalfWidth, kBodyHalfHeight, z0 } } },
                    front{ { { -kBodyHalfWidth, -kBodyHalfHeight, z1 }, { kBodyHalfWidth, -kBodyHalfHeight, z1 },
                             { kBodyHalfWidth, kBodyHalfHeight, z1 }, { -kBodyHalfWidth, kBodyHalfHeight, z1 } } };
                const vec3_f32 inside{ 0.0f, 0.0f, 0.5f * (z0 + z1) };
                face_part = camera_gizmo_shape::body;
                add_quad(back, inside);
                add_quad(front, inside);
                for (size_t i = 0; i < 4; ++i) {
                    add_quad({ back[i], back[(i + 1) % 4], front[(i + 1) % 4], front[i] }, inside);
                }
            }

            // Lens: its front is recessed inside the ring, so no two faces are coplanar
            face_part = camera_gizmo_shape::lens;
            add_turned(16, {
                { 0.11f, -kLensLength, plain },                       // cone
                { kOpenRadius - 0.01f, -kRingLength * 0.5f, plain },  // front
                { 0.0f, -kRingLength * 0.5f, hidden },
                { 0.0f, -kLensLength, hidden },                       // against the body
            }, around_z);

            face_part = camera_gizmo_shape::accent;
            add_turned(16, {
                { kOpenRadius, -kRingLength, plain },
                { kOpenRadius + kRing, -kRingLength, plain },
                { kOpenRadius + kRing, 0.0f, plain },
                { kOpenRadius, 0.0f, plain },
            }, around_z);

            add_reel(-kBodyHalfHeight - 0.23f, -kLensLength - 0.34f, 0.27f, 0.10f);
            add_reel(-kBodyHalfHeight - 0.15f, -kLensLength - 0.79f, 0.18f, 0.10f);

            TRIENGINE_ASSERT(shape.positions.size() == kNumVertices && shape.triangles.size() == kNumTriangles);
            return shape;
        }

    } // namespace

    std::shared_ptr<mesh_object> mesh_object::create_camera_gizmo(
        const float size,
        const camera_gizmo_colors& colors)
    {
        TRIENGINE_ASSERT(size > 0);

        constexpr lighting_mode kLighting = lighting_mode::unlit;

        static const camera_gizmo_shape shape = build_camera_gizmo_shape(kLighting == lighting_mode::lit);
        const std::array<color3_f32, camera_gizmo_shape::num_parts> palette{
            colors.body, colors.reels, colors.lens, colors.accent, colors.edge
        };

        auto mesh = std::make_shared<mesh_object>();
        const size_t num_vertices = shape.positions.size();
        mesh->vertex_positions.resize(num_vertices);
        mesh->vertex_colors.resize(num_vertices);
        mesh->vertex_normals = shape.normals;
        mesh->triangle_indices = shape.triangles;
        for (size_t i = 0; i < num_vertices; ++i) {
            const color3_f32& color = palette[shape.parts[i]];
            const float shade = (kLighting == lighting_mode::lit) ? 1.0f : shape.shades[i];
            mesh->vertex_positions[i] = shape.positions[i] * size;
            mesh->vertex_colors[i] = color3_f32{ color.r() * shade, color.g() * shade, color.b() * shade };
        }
        mesh->set_lighting_mode(kLighting);
        return mesh;
    }

} // namespace
