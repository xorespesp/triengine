// Unlit Texture-Shaded Object Fragment Shader (forward transparent pass)
// Used by mesh_renderer

#include "../includes/MBOIT.glsl"

////////////////////////////////////////////
// shader inputs
////////////////////////////////////////////
in VS_OUT
{
    vec3 fragPosInView; // view-space fragment position (for fog & MBOIT weight)
    vec2 texCoords; // texture uv coordinate
    flat uint objectIndex; // index of the object's record in `u_phongShadedObjects`
} fsi;

////////////////////////////////////////////
// shader outputs
////////////////////////////////////////////
// fso_accum, fso_moment0, ...: declared in MBOIT.glsl

////////////////////////////////////////////
// shader uniforms
////////////////////////////////////////////
layout(binding = 0) uniform sampler2D u_diffuseMap; // base color map (RGB)
#include "../includes/phong_shaded_object_block.glsl" // u_phongShadedObjects

// --- simple fog ---
#include "../includes/lighting_block.glsl" // u_simpleFog

void main()
{
    float alpha = u_phongShadedObjects.elements[fsi.objectIndex].alpha;

    // MBOIT moment pass: no shading needed.
    if (isMboitMomentPass()) {
        writeMboitMomentPass(alpha, -fsi.fragPosInView.z);
        return;
    }

    // Unlit, so scene lighting is not applied to the base color (except for fog)
    const vec3 baseColor = texture(u_diffuseMap, fsi.texCoords).rgb;

    // --- simple fog ---
    const vec3 resultColor = applySimpleFog(u_simpleFog, baseColor, fsi.fragPosInView);

    ////////////////////////////////////////////////////////////////////
    // MBOIT transparent pass
    ////////////////////////////////////////////////////////////////////

    const vec4 blendColor = vec4(resultColor, alpha);

    writeMboitTransparentPass(blendColor, -fsi.fragPosInView.z);
}
