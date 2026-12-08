#pragma once
#include <triengine/geometry/geometry_object_base.hh>
#include <triengine/utility/color_map.hh>
#include <triengine/utility/debug_utils.hh>

#include <vector>
#include <memory>
#include <limits>
#include <optional>

namespace triengine::geometry
{
    /// Axis used as the scalar source when colorizing a point cloud.
    enum class colorize_axis { x, y, z };

    /// Strategy for mapping a scalar field onto the `[0,1]` colormap domain.
    enum class colorize_mapping
    {
        linear,  /// linear min-max mapping
        dynamic  /// data-adaptive mapping via cumulative-histogram equalization
    };

    /// An explicit `[min, max]` scalar range for colorize normalization.
    /// (Unit: same as the colorize scalar field; [m] for the current methods)
    struct colorize_range
    {
        float min{};
        float max{};
    };

    /// Options controlling how a scalar field is normalized before colormap lookup.
    struct colorize_options
    {
        colorize_mapping mapping{ colorize_mapping::linear };

        /// Explicit scalar range for normalization. `std::nullopt` auto-derives
        /// the range from the cloud's finite scalar values.
        std::optional<colorize_range> range;

        /// Histogram bin count used by `colorize_mapping::dynamic` (ignored otherwise).
        int histogram_bins{ 4096 };
    };

    class pcd_object
        : public geometry_object_base
    {
    public:
        struct material_t
        {
            float ambient_intensity{ 1.0f }; /// ambient intensity; must be `>= 0`
            float diffuse_intensity{ 1.0f }; /// diffuse intensity; must be `>= 0`
            float specular_intensity{ 0.25f }; /// specular intensity; must be `>= 0`
            uint16_t shininess{ 128 }; /// object surface shininess scalar (must be `> 0`)
            float alpha{ 1.0f }; /// object transparency; must be `[0.0...1.0]`

            material_t() = default;

            bool is_valid() const noexcept {
                return
                    0.0f <= ambient_intensity &&
                    0.0f <= diffuse_intensity &&
                    0.0f <= specular_intensity &&
                    0 < shininess &&
                    0.0f <= alpha && alpha <= 1.0f;
            }
        };

    public:
        std::vector<vec3_f32> points; /// The position of the point cloud vertices (Unit: [m])
        std::vector<vec3_f32> normals; /// normal vectors
        std::vector<color3_f32> colors; /// normalized RGB
        material_t material;

    private:
        lighting_mode _lighting_mode{ lighting_mode::lit };

        void clone_impl(geometry_object_base& clone_dst) const override
        {
            auto& clone_to = dynamic_cast<std::decay_t<decltype(*this)>&>(clone_dst);
            clone_to.points = this->points;
            clone_to.normals = this->normals;
            clone_to.colors = this->colors;
            clone_to.material = this->material;
            clone_to._lighting_mode = this->_lighting_mode;
            clone_to.set_visible(this->is_visible());
            clone_to.set_model(this->get_model());
            clone_to.mark_dirty();
        }

    public:
        pcd_object()
            : geometry_object_base{ geometry_object_type::pointcloud }
        {}

        std::shared_ptr<pcd_object> clone() const {
            auto cloned = std::make_shared<pcd_object>();
            this->clone_impl(*cloned);
            return cloned;
        }

        void clone_to(pcd_object& clone_dst) const {
            this->clone_impl(clone_dst);
        }

        bool is_opaque() const noexcept {
            return std::fabs(1.0f - std::clamp(material.alpha, 0.0f, 1.0f)) < std::numeric_limits<float>::epsilon();
        }

        lighting_mode get_lighting_mode() const noexcept {
            return _lighting_mode;
        }

        void set_lighting_mode(lighting_mode mode) noexcept {
            _lighting_mode = mode;
        }

        /// Returns `true` if the point cloud contains point normals.
        bool has_normals() const noexcept {
            return !points.empty() && points.size() == normals.size();
        }

        /// Returns `true` if the point cloud contains point colors.
        bool has_colors() const noexcept {
            return !points.empty() && points.size() == colors.size();
        }

        /// Clears everything except the material, lighting mode, model and visibility.
        void clear();

        void paint_uniform_color(const color3_f32& color);

        /// Colorizes each point by its coordinate on the given `axis`, filling
        /// the `colors` vector by mapping the scalar field through `color_map`.
        void colorize_by_axis(
            colorize_axis axis,
            const utility::color_map& color_map = utility::color_map_presets::jet(),
            const colorize_options& options = {}
        );

        /// Colorizes each point by its Euclidean distance from `reference_point`,
        /// filling the `colors` vector by mapping the scalar field through `color_map`.
        void colorize_by_distance(
            const vec3_f32& reference_point = vec3_f32::Zero(),
            const utility::color_map& color_map = utility::color_map_presets::jet(),
            const colorize_options& options = {}
        );

        void apply_model_in_place() override {
            const mat4_f32& model_mat = this->get_model();
            for (vec3_f32& p : points) {
                p = (model_mat * p.homogeneous()).head<3>();
            }
            const mat3_f32 normal_mat = mat3_f32(model_mat.block<3, 3>(0, 0)).inverse().transpose();
            for (vec3_f32& n : normals) {
                n = (normal_mat * n).normalized();
            }
            this->mark_dirty();
            this->set_model(math::mat4_identity<float>());
        }

        vec3_f32 get_min_bound() const override {
            return this->compute_min_bound(points);
        }

        vec3_f32 get_max_bound() const override {
            return this->compute_max_bound(points);
        }
        
        vec3_f32 get_center() const override {
            return this->compute_center(points);
        }

        pcd_object& remove_duplicated_points();

        pcd_object& remove_non_finite_points(
            bool remove_nan_points = true,
            bool remove_inf_points = true
        );

    public:
        static std::shared_ptr<pcd_object> create() {
            return std::make_shared<pcd_object>();
        }

    }; // class

} // namespace