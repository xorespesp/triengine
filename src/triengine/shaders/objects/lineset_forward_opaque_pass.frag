// Lineset Object Fragment Shader (forward opaque pass)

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
    vec3 resultColor = fsi.fragColor;

    // --- simple fog ---
    resultColor.rgb = applySimpleFog(u_simpleFog, resultColor.rgb, fsi.fragPosInView);

    fso_fragColor = vec4(resultColor, 1.0/* alpha */);
}