// Screen Quad Vertex Shader
// NOTE: Shared by all full-screen passes, except ones that need their own vertex work (e.g. SMAA)

////////////////////////////////////////////
// shader inputs
////////////////////////////////////////////
layout (location = 0) in vec3 vsi_vertPos;
layout (location = 1) in vec2 vsi_texCoord;

////////////////////////////////////////////
// shader outputs
////////////////////////////////////////////
out VS_OUT {
    vec2 texCoord;
} vso;

void main()
{
    vso.texCoord = vsi_texCoord;
    gl_Position = vec4(vsi_vertPos, 1.0f);
}