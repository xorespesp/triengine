// Texture-Shaded Unlit Mesh Object Fragment Shader (forward transparent pass)

#include "includes/MBOIT.glsl"

////////////////////////////////////////////
// shader inputs
////////////////////////////////////////////
in VS_OUT
{
    vec3 fragPosInView; // view-space fragment position (for MBOIT weight)
    vec2 texCoords; // texture uv coordinate
    flat uint objectIndex; // index of the object's record in `u_phongShadedObjects`
} fsi;

////////////////////////////////////////////
// shader outputs
////////////////////////////////////////////
// fso_accum, fso_reveal, ...: declared in MBOIT.glsl

////////////////////////////////////////////
// shader uniforms
////////////////////////////////////////////
layout(binding = 0) uniform sampler2D u_diffuseMap; // base color map (RGB)
#include "includes/phong_shaded_object_block.glsl" // u_phongShadedObjects

void main()
{
    float alpha = u_phongShadedObjects.elements[fsi.objectIndex].alpha;

    // MBOIT moment pass: no shading needed.
    if (isMboitMomentPass()) {
        writeMboitMomentPass(alpha, -fsi.fragPosInView.z);
        return;
    }

    // Unlit: use the base color directly (no lighting applied).
    const vec3 baseColor = texture(u_diffuseMap, fsi.texCoords).rgb;

    ////////////////////////////////////////////////////////////////////
    // MBOIT color pass
    ////////////////////////////////////////////////////////////////////

    const vec4 blendColor = vec4(baseColor, alpha);

    writeMboitColorPass(blendColor, -fsi.fragPosInView.z);
}
