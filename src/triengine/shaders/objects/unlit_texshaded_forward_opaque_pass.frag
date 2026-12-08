// Unlit Texture-Shaded Object Fragment Shader (forward opaque pass)
// Used by mesh_renderer

////////////////////////////////////////////
// shader inputs
////////////////////////////////////////////
in VS_OUT
{
    vec3 fragPosInView; // view-space fragment position
    vec2 texCoords; // texture uv coordinate
} fsi;

////////////////////////////////////////////
// shader outputs
////////////////////////////////////////////
out vec4 fso_fragColor;

////////////////////////////////////////////
// shader uniforms
////////////////////////////////////////////
layout(binding = 0) uniform sampler2D u_diffuseMap; // base color map (RGB)

// --- simple fog ---
#include "../includes/lighting_block.glsl" // u_simpleFog

void main()
{
    // Unlit, so scene lighting is not applied to the base color (except for fog)
    const vec3 baseColor = texture(u_diffuseMap, fsi.texCoords).rgb;

    // --- simple fog ---
    const vec3 resultColor = applySimpleFog(u_simpleFog, baseColor, fsi.fragPosInView);

    fso_fragColor = vec4(resultColor, 1.0);
}
