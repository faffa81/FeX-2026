uniform sampler2D gGlassBackdrop;

uniform vec4 gGlassRect; // x, y, width and height of the panel, in UI pixels
uniform vec2 gGlassOrigin; // top left corner of the mapped UI screen, in UI pixels
uniform vec2 gGlassScreen; // size of the mapped UI screen, in UI pixels
uniform vec4 gGlassViewport; // viewport in framebuffer pixels, origin at the bottom left
uniform vec4 gGlassTint; // rgb = tint color, a = how much of it is mixed in
uniform float gGlassMode; // 0 = liquid glass, 1 = frosted glass
uniform float gGlassRadius; // corner radius of the panel, in UI pixels
uniform float gGlassStrength; // 0 = subtle, 1 = default, 2 = strong
uniform float gGlassTime; // seconds, drives the flow of the liquid glass

in vec2 vLocal;
out vec4 FragClr;

float Hash(vec2 Pos)
{
	return fract(sin(dot(Pos, vec2(12.9898, 78.233))) * 43758.5453);
}

// signed distance to a rounded rectangle, negative inside
float SdRoundRect(vec2 Pos, vec2 HalfSize, float Radius)
{
	vec2 q = abs(Pos) - HalfSize + Radius;
	return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - Radius;
}

vec3 Backdrop(vec2 Uv, vec2 Offset)
{
	// the offsets are in UI pixels (y pointing down), the backdrop is stored bottom up
	vec2 UvOffset = vec2(Offset.x, -Offset.y) / gGlassViewport.zw;
	return texture(gGlassBackdrop, clamp(Uv + UvOffset, vec2(0.001), vec2(0.999))).rgb;
}

// wide disc blur with a gaussian-ish falloff, reads like ground glass
vec3 FrostedBlur(vec2 Uv, float Radius)
{
	vec3 Sum = Backdrop(Uv, vec2(0.0)) * 0.2;
	float WeightSum = 0.2;
	for(int i = 0; i < 16; ++i)
	{
		float Index = float(i);
		float Angle = Index * 2.39996323; // golden angle, spreads the taps evenly
		float Distance = sqrt((Index + 0.5) / 16.0) * Radius;
		float Weight = 1.0 - 0.55 * (Distance / max(Radius, 1.0));
		Sum += Backdrop(Uv, vec2(cos(Angle), sin(Angle)) * Distance) * Weight;
		WeightSum += Weight;
	}
	return Sum / WeightSum;
}

void main()
{
	vec2 HalfSize = gGlassRect.zw * 0.5;
	vec2 Pos = vLocal - HalfSize;
	float Radius = clamp(gGlassRadius, 0.0, min(HalfSize.x, HalfSize.y));
	float Strength = clamp(gGlassStrength, 0.0, 2.0);

	float Distance = SdRoundRect(Pos, HalfSize, Radius);
	float Coverage = clamp(0.5 - Distance, 0.0, 1.0);
	if(Coverage <= 0.0)
		discard;

	// 1 at the border of the panel, 0 in its center
	float Edge = 1.0 - clamp(-Distance / max(Radius, 6.0), 0.0, 1.0);

	// screen space normal of the rounded rectangle, screen space derivatives keep it stable
	vec2 Normal = normalize(vec2(dFdx(Distance), -dFdy(Distance)) + vec2(0.00001));

	vec2 Uv = (gl_FragCoord.xy - gGlassViewport.xy) / gGlassViewport.zw;

	// the effects are tuned in UI pixels, the framebuffer can be larger than that
	float Scale = max(gGlassViewport.w / max(gGlassScreen.y, 1.0), 1.0);

	vec3 Color;
	if(gGlassMode < 0.5)
	{
		// liquid glass: the backdrop is bent towards the edges and slowly flows, and
		// every color channel bends a little differently, like thick real glass does
		vec2 Bend = Normal * (0.55 + 0.45 * Edge) * (9.0 * Strength) * Scale;
		vec2 Flow = vec2(
				    sin(gGlassTime * 0.55 + Pos.y * 0.021),
				    cos(gGlassTime * 0.47 + Pos.x * 0.017)) *
			(1.5 * Strength) * Scale;
		vec2 Refracted = Bend + Flow;

		Color = vec3(
			Backdrop(Uv, Refracted * 1.06).r,
			Backdrop(Uv, Refracted).g,
			Backdrop(Uv, Refracted * 0.92).b);

		// caustic like highlight on the edge the light hits, plus a faint inner glow
		float Specular = pow(clamp(dot(Normal, normalize(vec2(-0.65, -0.76))) * 0.5 + 0.5, 0.0, 1.0), 6.0);
		Color += vec3(1.0) * Specular * Edge * 0.55;
		Color *= 1.0 + 0.05 * (1.0 - Edge);
	}
	else
	{
		// frosted glass: blurred, slightly desaturated and grained backdrop
		Color = FrostedBlur(Uv, (4.0 + 16.0 * Strength) * Scale);
		float Luma = dot(Color, vec3(0.299, 0.587, 0.114));
		Color = mix(Color, vec3(Luma), 0.2);
		Color += vec3(Hash(gl_FragCoord.xy * 0.7 + gGlassTime) - 0.5) * 0.02;

		float Specular = pow(clamp(dot(Normal, normalize(vec2(-0.6, -0.8))) * 0.5 + 0.5, 0.0, 1.0), 4.0);
		Color += vec3(1.0) * Specular * Edge * 0.3;
	}

	Color = mix(Color, gGlassTint.rgb, gGlassTint.a);

	// faint light sheen from the top, so the surface still reads as glass over dark backdrops
	float Vertical = clamp(Pos.y / max(HalfSize.y, 1.0), -1.0, 1.0);
	Color += vec3(0.05) * (1.0 - (Vertical * 0.5 + 0.5));

	// thin bright border where the glass meets the rest of the UI
	float Border = smoothstep(1.5, 0.0, abs(Distance + 0.75)) * 0.35;
	Color += vec3(Border);

	FragClr = vec4(Color, Coverage);
}
