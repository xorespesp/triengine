// Phong Vertex-Shaded Object Fragment Shader (forward transparent pass)
// Used by mesh_renderer and pcd_renderer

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
    vec3 fragColor; // fragment color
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
    
    const vec3 ambientColor = fsi.fragColor * material.ambientIntensity;
    const vec3 diffuseColor = fsi.fragColor * material.diffuseIntensity;
    const vec3 specularColor = vec3(1.0) * material.specularIntensity;
    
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
        resultColor = fsi.fragColor;
    }
    
    // --- simple fog ---
    resultColor.rgb = applySimpleFog(u_simpleFog, resultColor.rgb, fsi.fragPosInView);

    ////////////////////////////////////////////////////////////////////
    // MBOIT transparent pass
    ////////////////////////////////////////////////////////////////////

	const vec4 blendColor = vec4(resultColor, alpha);

    writeMboitTransparentPass(blendColor, -fsi.fragPosInView.z);
}