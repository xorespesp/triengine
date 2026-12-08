// Unlit Vertex-Shaded Object Fragment Shader (forward opaque pass)
// Used by mesh_renderer and pcd_renderer

////////////////////////////////////////////
// shader inputs
////////////////////////////////////////////
in VS_OUT
{
    vec3 fragPosInView; // view-space fragment position
    vec3 fragColor; // fragment color
} fsi;

////////////////////////////////////////////
// shader outputs
////////////////////////////////////////////
out vec4 fso_fragColor;

////////////////////////////////////////////
// shader uniforms
////////////////////////////////////////////

// --- simple fog ---
#include "../includes/lighting_block.glsl" // u_simpleFog

void main()
{
    // Unlit, so scene lighting is not applied to the interpolated vertex color (except for fog)
    const vec3 baseColor = fsi.fragColor;

    // --- simple fog ---
    const vec3 resultColor = applySimpleFog(u_simpleFog, baseColor, fsi.fragPosInView);

    fso_fragColor = vec4(resultColor, 1.0);
}
