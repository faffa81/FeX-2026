uniform sampler2D gGlassBackdrop;

uniform vec4 gGlassRect; // x, y, width and height of the panel, in UI pixels
uniform vec2 gGlassOrigin; // top left corner of the mapped UI screen, in UI pixels
uniform vec2 gGlassScreen; // size of the mapped UI screen, in UI pixels
uniform vec4 gGlassViewport; // viewport in framebuffer pixels, origin at the bottom left
uniform vec4 gGlassTint; // rgb = tint color, a = how much of it is mixed in
uniform float gGlassMode; // 0 = liquid glass, 1 = frosted glass
uniform float gGlassRadius; // corner radius of the panel, in UI pixels
uniform float gGlassStrength; // 0 = subtle, 1 = default, 2 = strong
uniform float gGlassShine; // 0 = no animated light, 1 = full
uniform float gGlassTime; // seconds, drives the flow and the light sweep

in vec2 vLocal;
out vec4 FragClr;

float Hash(vec2 Pos)
{
	return fract(sin(dot(Pos, vec2(12.9898, 78.233))) * 43758.5453);
}

// smooth value noise, enough for the slow flow of a thick liquid
float Noise(vec2 Pos)
{
	vec2 Cell = floor(Pos);
	vec2 Frac = fract(Pos);
	Frac = Frac * Frac * (3.0 - 2.0 * Frac);

	float A = Hash(Cell);
	float B = Hash(Cell + vec2(1.0, 0.0));
	float C = Hash(Cell + vec2(0.0, 1.0));
	float D = Hash(Cell + vec2(1.0, 1.0));
	return mix(mix(A, B, Frac.x), mix(C, D, Frac.x), Frac.y);
}

float Fbm(vec2 Pos)
{
	return Noise(Pos) * 0.55 + Noise(Pos * 2.03 + 17.3) * 0.28 + Noise(Pos * 4.01 + 5.7) * 0.17;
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
vec3 FrostedBlur(vec2 Uv, vec2 Flow, float Radius)
{
	vec3 Sum = Backdrop(Uv, Flow * 0.35) * 0.16;
	float WeightSum = 0.16;
	for(int i = 0; i < 14; ++i)
	{
		float Index = float(i);
		float Angle = Index * 2.39996323; // golden angle, spreads the taps evenly
		float Distance = sqrt((Index + 0.5) / 14.0) * Radius;
		float Weight = 1.0 - 0.6 * (Distance / max(Radius, 1.0));
		vec2 Offset = vec2(cos(Angle), sin(Angle)) * Distance + Flow;
		Sum += Backdrop(Uv, Offset) * Weight;
		WeightSum += Weight;
	}
	return Sum / WeightSum;
}

// soft diagonal light band, sweeps across the panel as time passes
float LightSweep(vec2 Pos, float Width)
{
	vec2 Dir = normalize(vec2(0.82, 0.42));
	float Coord = dot(Pos, Dir) / max(Width, 1.0);
	float Band = fract(Coord * 1.35 - gGlassTime * 0.085);
	float Distance = abs(Band - 0.5) * 2.0;
	return pow(clamp(1.0 - Distance, 0.0, 1.0), 5.0);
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
	float Edge = 1.0 - clamp(-Distance / max(Radius * 1.25, 9.0), 0.0, 1.0);

	// screen space normal of the rounded rectangle, screen space derivatives keep it stable
	vec2 Normal = normalize(vec2(dFdx(Distance), -dFdy(Distance)) + vec2(0.00001));

	vec2 Uv = (gl_FragCoord.xy - gGlassViewport.xy) / gGlassViewport.zw;

	// the effects are tuned in UI pixels, the framebuffer can be larger than that
	float Scale = max(gGlassViewport.w / max(gGlassScreen.y, 1.0), 1.0);

	// the slow flow field that makes the surface feel liquid instead of a bent rectangle
	float FlowA = Fbm(Pos * 0.016 + vec2(gGlassTime * 0.055, -gGlassTime * 0.041));
	float FlowB = Fbm(Pos * 0.027 + vec2(-gGlassTime * 0.047, gGlassTime * 0.033) + 13.7);
	vec2 Flow = vec2(FlowA, FlowB) - 0.5;
	Flow += vec2(sin(Pos.y * 0.043 + gGlassTime * 0.9), cos(Pos.x * 0.037 - gGlassTime * 0.8)) * 0.06;

	vec3 Color;
	if(gGlassMode < 0.5)
	{
		// liquid glass: the backdrop bends towards the edges and flows, and every
		// color channel bends a little differently, like thick real glass does
		vec2 LensNormal = normalize(Normal * (0.22 + 1.15 * Edge) + Flow * (0.7 + 0.3 * Edge));
		float LensPower = (1.5 + 18.0 * Edge * Edge) * Scale * Strength;
		vec2 Refracted = LensNormal * LensPower;
		Refracted += Flow * (2.5 * Scale * Strength);

		Color = vec3(
			Backdrop(Uv, Refracted * 1.12).r,
			Backdrop(Uv, Refracted).g,
			Backdrop(Uv, Refracted * 0.88).b);

		// small scale ripple, sampled once so the surface keeps a liquid sparkle
		vec2 Sparkle = Flow * vec2(14.0, 9.0) * Scale;
		float SparkleMask = Backdrop(Uv, Sparkle).g * Backdrop(Uv, -Sparkle).r;
		Color += vec3(0.6, 0.75, 1.0) * pow(SparkleMask, 6.0) * 0.10 * Strength;

		// light that reaches the bevel is collected and thrown back, the moving band
		// is the highlight of the glass, not a painted gradient
		float Specular = pow(clamp(dot(vec3(LensNormal, 0.32), normalize(vec3(-0.55, -0.7, 0.55))), 0.0, 1.0), 26.0);
		float Sweep = LightSweep(Pos, gGlassScreen.x);
		float Shine = (Specular * (0.22 + 0.38 * Edge) + Sweep * (0.05 + 0.10 * Edge)) * gGlassShine;
		Color += vec3(1.0, 0.98, 0.94) * Shine;

		// thickness: a subtle inner shadow near the rim and a cool inner glow
		Color *= 1.0 - 0.12 * smoothstep(4.0, 0.0, -Distance);
		Color += vec3(0.02, 0.03, 0.05) * (1.0 - Edge);
	}
	else
	{
		// frosted glass: blurred, slightly desaturated and grained backdrop
		Color = FrostedBlur(Uv, Flow * 3.0 * Scale, (5.0 + 22.0 * Strength) * Scale);
		float Luma = dot(Color, vec3(0.299, 0.587, 0.114));
		Color = mix(Color, vec3(Luma), 0.22);
		Color += vec3(Hash(gl_FragCoord.xy * 0.73 + gGlassTime) - 0.5) * 0.025;

		float Specular = pow(clamp(dot(Normal, normalize(vec2(-0.6, -0.8))) * 0.5 + 0.5, 0.0, 1.0), 4.0);
		float Sweep = LightSweep(Pos, gGlassScreen.x);
		Color += vec3(1.0, 0.99, 0.97) * (Specular * Edge * 0.30 + Sweep * 0.05) * gGlassShine;
	}

	Color = mix(Color, gGlassTint.rgb, gGlassTint.a);

	// faint light sheen from the top, so the surface still reads as glass over dark backdrops
	float Vertical = clamp(Pos.y / max(HalfSize.y, 1.0), -1.0, 1.0);
	Color += vec3(0.045) * (1.0 - (Vertical * 0.5 + 0.5));

	// thin bright border where the glass meets the rest of the UI, slightly stronger
	// on the top edge where the light source is
	float Border = smoothstep(1.6, 0.0, abs(Distance + 0.8));
	float TopEdge = clamp(-Vertical, 0.0, 1.0);
	Color += vec3(0.9, 0.95, 1.0) * Border * (0.26 + 0.12 * TopEdge);

	// keep the corners from looking flat
	Color *= 1.0 - 0.03 * smoothstep(0.4, 1.0, length(Pos / max(HalfSize, vec2(1.0))));

	FragClr = vec4(Color, Coverage);
}
