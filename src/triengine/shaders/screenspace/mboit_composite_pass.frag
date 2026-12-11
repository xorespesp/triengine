// MBOIT Composite Pass Fragment Shader
//
// Ref: `resolveMoments()` of MomentOIT.hlsli, the shader code of
//      Munstermann et al., "Moment-Based Order-Independent Transparency" (I3D 2018)
//      https://momentsingraphics.de/Media/I3D2018/Muenstermann2018-MBOITCode.zip

////////////////////////////////////////////
// shader outputs
////////////////////////////////////////////
layout (location = 0) out vec4 fso_fragColor;

////////////////////////////////////////////
// shader uniforms
////////////////////////////////////////////
layout (binding = 0) uniform sampler2D u_accum;   // color accumulation buffer
layout (binding = 1) uniform sampler2D u_moment0; // moment b0, total blocking

void main()
{
	// fragment coordination
	const ivec2 fragCoords = ivec2(gl_FragCoord.xy);

	// moment b0 of this pixel, the total blocking by its transparent fragments
	const float b0 = texelFetch(u_moment0, fragCoords, 0).r;

	// save the blending and color texture fetch cost if there is not a transparent fragment
	if (b0 <= 0.0) {
		discard;
	}

	// Total transmittance, the share of the background that shows through.
	// The absorbance sums -ln(1 - alpha), so exp(-b0) is the product of (1 - alpha).
	// (what a WBOIT reveal buffer would hold)
	const float totalTransmittance = exp(-b0);

	// fragment color
	const vec4 accumulation = texelFetch(u_accum, fragCoords, 0);

	// The weights are transmittances and may all be tiny, so only their ratio counts.
	const vec3 average_color = accumulation.rgb / max(accumulation.a, 1e-30);

	// blend pixels
	fso_fragColor = vec4(average_color, 1.0f - totalTransmittance);
}