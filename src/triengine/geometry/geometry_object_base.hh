#pragma once
#include <triengine/common.h>
#include <triengine/math/math3d.hh>
#include <triengine/utility/debug_utils.hh>
#include <triengine/utility/noncopyable.hh>

#include <string>

namespace triengine::geometry
{
    using geometry_object_id_t = uint64_t; // unique id

    enum class geometry_object_type {
        mesh,
        pointcloud,
        lineset,
        skeleton,
    };
    
    class geometry_object_base
    {
    private:
        const geometry_object_id_t _id;
        const geometry_object_type _type;
        
        std::string _name;
        mat4_f32 _model{ math::mat4_identity<float>() };

        bool _flag_visible = true;
        mutable bool _flag_dirty = true; // upload to gpu?

    public:
        explicit geometry_object_base(geometry_object_type type);
        virtual ~geometry_object_base() = default;

        geometry_object_id_t get_id() const noexcept {
            return _id;
        }

        geometry_object_type get_type() const noexcept {
            return _type;
        }
        
        bool has_name() const noexcept {
            return !_name.empty();
        }
        
        const std::string& get_name() const {
            return _name;
        }

        void set_name(std::string name) {
            _name = std::move(name);
        }

        bool is_visible() const noexcept {
            return _flag_visible;
        }

        void set_visible(bool visible) noexcept {
            _flag_visible = visible;
        }

        bool is_dirty() const noexcept {
            return _flag_dirty;
        }

        void mark_dirty() const noexcept {
            _flag_dirty = true;
        }

        void clear_dirty() const noexcept {
            _flag_dirty = false;
        }

        const mat4_f32& get_model() const noexcept {
            return _model;
        }

        void set_model(const mat4_f32& model) {
            _model = model;
            this->_on_model_changed();
        }

        /// Sets the translation of the model matrix.
        /// \param t translation
        void set_translation(const vec3_f32& t) {
            _model.block<3, 1>(0, 3) = t;
            this->_on_model_changed();
        }

        /// Sets the rotation of the model matrix, keeping its scale. Assumes no shear.
        /// \param R rotation
        void set_rotation(const mat3_f32& R);

        /// \param Q rotation
        void set_rotation(const quat_f32& Q) {
            this->set_rotation(mat3_f32{ Q.toRotationMatrix() });
        }

        /// `model = T(t) * model`: moves along the parent (world) axes.
        /// \param t translation
        void translate_in_parent(const vec3_f32& t) {
            this->transform_in_parent(math::extend_to_mat4(t));
        }

        /// `model = R * model`: rotates about the parent (world) origin.
        /// \param R rotation
        void rotate_in_parent(const mat3_f32& R) {
            this->transform_in_parent(math::extend_to_mat4(R));
        }

        /// \param Q rotation
        void rotate_in_parent(const quat_f32& Q) {
            this->transform_in_parent(math::extend_to_mat4(Q));
        }

        /// `model = T * model`: `T` applies in the parent (world) space.
        /// \param T transform
        void transform_in_parent(const mat4_f32& T) {
            _model = T * _model;
            this->_on_model_changed();
        }

        /// Moves by `t` along the object's own axes; its scale does not apply.
        /// \param t translation
        void translate_local(const vec3_f32& t);

        /// Rotates in place, about the object's own axes, keeping its scale. Assumes no shear.
        /// \param R rotation
        void rotate_local(const mat3_f32& R);

        /// \param Q rotation
        void rotate_local(const quat_f32& Q) {
            this->rotate_local(mat3_f32{ Q.toRotationMatrix() });
        }

        /// `model = model * T`: `T` applies in the object's own space.
        /// \param T transform
        void transform_local(const mat4_f32& T) {
            _model = _model * T;
            this->_on_model_changed();
        }

        /// NOTE: Derived classes are responsible for implementing it.
        virtual void apply_model_in_place() {
            TRIENGINE_PANIC("not implemented");
        }

        /// Returns min bounds for geometry coordinates.
        /// NOTE: Derived classes are responsible for implementing it.
        virtual vec3_f32 get_min_bound() const {
            TRIENGINE_PANIC("not implemented");
            //return math::vec3_all(0.0f);
        }

        /// Returns max bounds for geometry coordinates.
        /// NOTE: Derived classes are responsible for implementing it.
        virtual vec3_f32 get_max_bound() const {
            TRIENGINE_PANIC("not implemented");
            //return math::vec3_all(0.0f);
        }
        
        /// Returns the center of the geometry coordinates.
        /// NOTE: Derived classes are responsible for implementing it.
        virtual vec3_f32 get_center() const {
            TRIENGINE_PANIC("not implemented");
            //return math::vec3_all(0.0f);
        }

    protected:
        /// Compute min bound of a list points.
        vec3_f32 compute_min_bound(
                const std::vector<vec3_f32>& points) const;
        
        /// Compute max bound of a list points.
        vec3_f32 compute_max_bound(
                const std::vector<vec3_f32>& points) const;
        
        /// Computer center of a list of points.
        vec3_f32 compute_center(
                const std::vector<vec3_f32>& points) const;

        /// Called after every change of the model matrix. Must not change it again.
        virtual void _on_model_changed() {}

    protected:
        // NOTE: 
        // - C.67, C.130
        // - https://stackoverflow.com/q/43586090

        geometry_object_base(const geometry_object_base&) = delete;
        geometry_object_base& operator=(const geometry_object_base&) = delete;
        geometry_object_base(geometry_object_base&&) = delete;
        geometry_object_base& operator=(geometry_object_base&&) = delete;

        virtual void clone_impl(geometry_object_base& clone_dst) const = 0;

    }; // class

} // namespace