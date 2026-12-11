// Phong Texture-Shaded Object Fragment Shader (forward transparent pass)
// Used by mesh_renderer

#define USE_BLINN_PHONG_SHADING 1
//#define DISABLE_TWO_SIDED_LIGHTING 1
#include "../includes/MBOIT.glsl"

////////////////////////////////////////////
// shader inputs
////////////////////////////////////////////
in VS_OUT
{
    vec3 fragPosInView; // view-space fragment position
    vec3 fragNormalInView; // view-space fragment normal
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

// --- lights and fog ---
#include "../includes/lighting_block.glsl" // u_dirLight, u_pointLight, u_simpleFog

// --- materials ---
layout(binding = 0) uniform sampler2D u_diffuseMap; // diffuse color map (RGB)
layout(binding = 1) uniform sampler2D u_specularMap; // specular color map (grayscale)

// --- object records ---
#include "../includes/phong_shaded_object_block.glsl" // u_phongShadedObjects

void main()
{
    PhongShadedObjectMaterial material = u_phongShadedObjects.elements[fsi.objectIndex].material;
    float alpha = u_phongShadedObjects.elements[fsi.objectIndex].alpha;

    // MBOIT moment pass: no shading needed.
    if (isMboitMomentPass()) {
        writeMboitMomentPass(alpha, -fsi.fragPosInView.z);
        return;
    }

    ////////////////////////////////////////////////////////////////////
    // Forward Lighting pass
    ////////////////////////////////////////////////////////////////////

    const vec3 fragNormalInView = normalize(fsi.fragNormalInView); // view-space fragment normal
    const vec3 eyeDirInView = normalize(-fsi.fragPosInView); // view-space eye(view) direction; 
                                                             // the viewer is always at `(0,0,0)`, so eye(view) direction is: `(0,0,0) - Position == -Position`
    
    const vec3 diffuseMapColor = texture(u_diffuseMap, fsi.texCoords).rgb;
    const float specularMapColor = texture(u_specularMap, fsi.texCoords).r;

    const vec3 ambientColor = diffuseMapColor * material.ambientIntensity;
    const vec3 diffuseColor = diffuseMapColor * material.diffuseIntensity;
    const vec3 specularColor = vec3(specularMapColor) * material.specularIntensity;

    vec3 resultColor = vec3(0.0);
    
    // Apply directional light
    if (u_dirLight.enabled) {
        resultColor += calcDirLightInViewSpace(
            eyeDirInView,
            fragNormalInView, 
            u_dirLight,
            ambientColor,
            diffuseColor,
            specularColor,
            material.shininess 
        );
    }

    // Apply point light
    if (u_pointLight.enabled) {
        resultColor += calcPointLightInViewSpace(
            eyeDirInView,
            fsi.fragPosInView,
            fragNormalInView, 
            u_pointLight,
            ambientColor,
            diffuseColor,
            specularColor,
            material.shininess
        );
    }
    
    // If no any lights, fallback to base color
    if (!u_dirLight.enabled && !u_pointLight.enabled) {
        resultColor = diffuseMapColor;
    }
    
    // --- simple fog ---
    resultColor.rgb = applySimpleFog(u_simpleFog, resultColor.rgb, fsi.fragPosInView);

    ////////////////////////////////////////////////////////////////////
    // MBOIT transparent pass
    ////////////////////////////////////////////////////////////////////

	const vec4 blendColor = vec4(resultColor, alpha);
    
    writeMboitTransparentPass(blendColor, -fsi.fragPosInView.z);
}