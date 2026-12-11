// Moment-based OIT, included by every fragment shader that draws transparent objects. They are drawn twice:
//   1. moment pass: sums, per pixel, how much is absorbed at which depth
//   2. transparent pass: adds up the colors, each weighted by the transmittance in front of it (from those sums)
//
// Ref: Munstermann et al., "Moment-Based Order-Independent Transparency" (I3D 2018)
//      https://momentsingraphics.de/I3D2018.html
//      https://momentsingraphics.de/Media/I3D2018/Muenstermann2018-MBOITCode.zip (MomentOIT.hlsli, MomentMath.hlsli)
//      McGuire and Bavoil, "Weighted Blended Order-Independent Transparency" (JCGT 2013)
//
// See: `renderer::mboit_block` (renderer/mboit_block.hh)
layout(std140, binding = 2) uniform MboitBlock
{
    int u_mboitPass;            // 0: moment pass, 1: transparent pass
    float u_mboitLogNear;       // ln(near plane distance)
    float u_mboitInvLogRange;   // 1 / (ln(far) - ln(near))
};

// Sums of the moment pass, read in the transparent pass.
layout(binding = 14) uniform sampler2D u_mboitMoment0; // moment b0, total blocking
layout(binding = 15) uniform sampler2D u_mboitMoments; // moment b1..b4, depths of the blocking

layout(location = 0) out vec4 fso_accum;    // transparent pass: weighted color, weighted alpha
layout(location = 1) out float fso_moment0; // moment pass: moment b0, total blocking (same role as WBOIT's reveal buffer)
layout(location = 2) out vec4 fso_moments;  // moment pass: moment b1..b4, depths of the blocking

// An alpha of 1 would absorb without bound.
const float kMboitMaxAbsorbance = 10.0;

// Keeps the reconstruction stable with 32-bit float sums. Larger blurs the depths together.
const float kMboitMomentBias = 5e-7;

// Share of what is absorbed at exactly the depth asked for that counts as in front of it.
const float kMboitSameDepthShare = 0.5;

bool isMboitMomentPass()
{
    return u_mboitPass == 0;
}

float mboitAbsorbance(float alpha)
{
    return min(-log(max(1.0 - alpha, 1e-30)), kMboitMaxAbsorbance);
}

// Linear eye-space distance to [-1, 1], logarithmic between the near and far planes.
float mboitWarpDepth(float viewSpaceDist)
{
    const float depth01 = (log(max(viewSpaceDist, 1e-6)) - u_mboitLogNear) * u_mboitInvLogRange;
    return clamp(depth01 * 2.0 - 1.0, -1.0, 1.0);
}

// Moment pass: call it instead of shading the fragment.
// Ref: `generateMoments()` of MomentOIT.hlsli
void writeMboitMomentPass(float alpha, float viewSpaceDist/* linear eye-space distance, e.g. -fragPosInView.z */)
{
    const float absorbance = mboitAbsorbance(alpha);
    const float depth = mboitWarpDepth(viewSpaceDist);
    const float depth2 = depth * depth;

    fso_moment0 = absorbance;
    fso_moments = vec4(depth, depth2, depth2 * depth, depth2 * depth2) * absorbance;
    fso_accum = vec4(0.0);
}

// Transmittance in front of `depth`, from four power moments `b` of the absorbance over depth.
// (normalized by the total absorbance `b0`)
//
// The moments are matched by absorbance placed at three depths, one of them `depth` itself;
// what lies in front of `depth` is then summed up.
//
// Ref: `computeTransmittanceAtDepthFrom4PowerMoments()` of MomentMath.hlsli
float mboitTransmittanceFromMoments(float b0, vec4 b, float depth)
{
    b = mix(b, vec4(0.0, 0.375, 0.0, 0.375), kMboitMomentBias);

    // Cholesky factorization of the Hankel matrix of the moments
    const float L21D11 = b.z - b.x * b.y;
    const float D11 = b.y - b.x * b.x;
    const float invD11 = 1.0 / D11;
    const float L21 = L21D11 * invD11;
    const float D22 = (b.w - b.y * b.y) - L21D11 * L21;

    // Solve for the polynomial whose roots are the other two depths
    vec3 c = vec3(1.0, depth, depth * depth);
    c.y -= b.x;
    c.z -= b.y + L21 * c.y;
    c.y *= invD11;
    c.z /= D22;
    c.y -= L21 * c.z;
    c.x -= dot(c.yz, b.xy);

    const float p = c.y / c.z;
    const float q = c.x / c.z;
    const float r = sqrt(max(p * p * 0.25 - q, 0.0));
    const vec3 z = vec3(depth, -p * 0.5 - r, -p * 0.5 + r);

    // Absorbance in front of `depth`: all of what is nearer, a share of what is at it
    const vec3 f = vec3(kMboitSameDepthShare, (z.y < z.x) ? 1.0 : 0.0, (z.z < z.x) ? 1.0 : 0.0);
    const float f01 = (f.y - f.x) / (z.y - z.x);
    const float f12 = (f.z - f.y) / (z.z - z.y);
    const float f012 = (f12 - f01) / (z.z - z.x);
    const float p1 = f01 - f012 * z.y;
    const float absorbance01 = (f.x - p1 * z.x) + b.x * (p1 - f012 * z.x) + b.y * f012;

    const float transmittance = exp(-b0 * absorbance01);
    return isnan(transmittance) ? 1.0 : clamp(transmittance, 0.0, 1.0);
}

// Transparent pass: call it with the shaded fragment.
// Ref: `resolveMoments()` of MomentOIT.hlsli
void writeMboitTransparentPass(vec4 blendColor/* not premultiplied */, float viewSpaceDist)
{
    const ivec2 pixel = ivec2(gl_FragCoord.xy);
    const float b0 = texelFetch(u_mboitMoment0, pixel, 0).r;

    // The weight is the transmittance in front of the fragment.
    float weight = 1.0;
    if (b0 > 1e-4) {
        const vec4 b = texelFetch(u_mboitMoments, pixel, 0) / b0;
        weight = mboitTransmittanceFromMoments(b0, b, mboitWarpDepth(viewSpaceDist));

        // The fragment is itself at its depth: take its own part out again.
        weight = min(weight * exp(kMboitSameDepthShare * mboitAbsorbance(blendColor.a)), 1.0);
    }
    weight = max(weight, 1e-20); // a fragment behind everything still counts for something

    fso_accum = vec4(blendColor.rgb * blendColor.a, blendColor.a) * weight;
    fso_moment0 = 0.0;
    fso_moments = vec4(0.0);
}
