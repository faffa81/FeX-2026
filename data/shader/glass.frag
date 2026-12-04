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
uniform float gGlassOpacity; // whole-panel opacity for fading toasts
uniform float gGlassTime; // seconds, drives the flow and the light sweep

in vec2 vLocal;
out vec4 FragClr;

float Hash(vec2 Pos)
{
	return fract(sin(dot(Pos, vec2(12.9898, 78.233))) * 43758.5453);
}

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
	return Noise(Pos) * 0.58 + Noise(Pos * 2.07 + 11.3) * 0.27 + Noise(Pos * 4.11 + 3.9) * 0.15;
}

float SdRoundRect(vec2 Pos, vec2 HalfSize, float Radius)
{
	vec2 q = abs(Pos) - HalfSize + Radius;
	return min(max(q.x, q.y), 0.0) + length(max(q, 0.0)) - Radius;
}

vec3 Backdrop(vec2 Uv, vec2 Offset)
{
	vec2 UvOffset = vec2(Offset.x, -Offset.y) / gGlassViewport.zw;
	return texture(gGlassBackdrop, clamp(Uv + UvOffset, vec2(0.001), vec2(0.999))).rgb;
}

vec3 FrostedBlur(vec2 Uv, vec2 Flow, float Radius)
{
	// A tighter ground-glass blur. The previous very wide radius pulled the
	// bright menu scene into one large ghost in the middle of every panel.
	vec3 Sum = Backdrop(Uv, Flow * 0.20) * 0.14;
	float WeightSum = 0.14;
	for(int i = 0; i < 16; ++i)
	{
		float Index = float(i);
		float Angle = Index * 2.39996323;
		float Distance = sqrt((Index + 0.5) / 16.0) * Radius;
		float Weight = 1.0 - 0.7 * (Distance / max(Radius, 1.0));
		vec2 Offset = vec2(cos(Angle), sin(Angle)) * Distance + Flow;
		Sum += Backdrop(Uv, Offset) * Weight;
		WeightSum += Weight;
	}
	return Sum / WeightSum;
}

float LightSweep(vec2 Pos, float Width)
{
	vec2 Dir = normalize(vec2(0.78, 0.46));
	float Coord = dot(Pos, Dir) / max(Width, 1.0);
	float Band = fract(Coord * 1.2 - gGlassTime * 0.055);
	float Distance = abs(Band - 0.5) * 2.0;
	return pow(clamp(1.0 - Distance, 0.0, 1.0), 7.0);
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

	// Screen-space height of one UI pixel. Effects are authored in UI pixels so
	// the rim stays the same visual thickness at every resolution and DPI.
	float Scale = max(gGlassViewport.w / max(gGlassScreen.y, 1.0), 1.0);
	float EdgeBand = max(min(HalfSize.x, HalfSize.y) * 0.22, 8.0);
	float Edge = 1.0 - clamp(-Distance / EdgeBand, 0.0, 1.0);
	Edge = Edge * Edge;

	vec2 Uv = (gl_FragCoord.xy - gGlassViewport.xy) / gGlassViewport.zw;

	// Slow, tiny flow. Keeping it under a few pixels is what separates polished
	// glass from a wobbling puddle and stops the scene from visibly duplicating.
	float FlowA = Fbm(Pos * 0.012 + vec2(gGlassTime * 0.035, -gGlassTime * 0.028));
	float FlowB = Fbm(Pos * 0.023 + vec2(-gGlassTime * 0.031, gGlassTime * 0.023) + 9.7);
	vec2 Flow = (vec2(FlowA, FlowB) - 0.5);

	vec2 Normal = normalize(vec2(dFdx(Distance), -dFdy(Distance)) + vec2(0.00001));
	float TopEdge = clamp(-Pos.y / max(HalfSize.y, 1.0), 0.0, 1.0);

	vec3 Color;
	if(gGlassMode < 0.5)
	{
		// Liquid glass: the center is clear and only the bevel pulls the scene.
		float Lens = (0.45 + 7.5 * Edge) * Scale * Strength;
		vec2 Refracted = Normal * Lens + Flow * (0.55 + 1.15 * Edge) * Scale * Strength;
		Color = vec3(
			Backdrop(Uv, Refracted * 1.012).r,
			Backdrop(Uv, Refracted).g,
			Backdrop(Uv, Refracted * 0.988).b);

		// A narrow top-left sheen, not a large white hotspot.
		float Rim = smoothstep(0.66, 1.0, Edge);
		float Sheen = Rim * (0.055 + 0.12 * TopEdge);
		float Sweep = LightSweep(Pos, gGlassRect.z) * (0.018 + 0.035 * Edge);
		Color += vec3(0.86, 0.93, 1.0) * (Sheen + Sweep) * gGlassShine;

		// Slight inner shade near the rim gives the glass thickness.
		Color *= 1.0 - 0.055 * smoothstep(3.0, 0.0, -Distance);
	}
	else
	{
		// Frosted ground glass: local blur, almost no bloom, fine grain.
		Color = FrostedBlur(Uv, Flow * 1.8 * Scale, (3.0 + 11.0 * Strength) * Scale);
		float Luma = dot(Color, vec3(0.299, 0.587, 0.114));
		Color = mix(Color, vec3(Luma), 0.10);
		Color += vec3(Hash(gl_FragCoord.xy * 0.71 + gGlassTime) - 0.5) * 0.012;
		float Sweep = LightSweep(Pos, gGlassRect.z) * 0.028;
		Color += vec3(1.0, 0.98, 0.94) * (Sweep + Edge * 0.010) * gGlassShine;
	}

	Color = mix(Color, gGlassTint.rgb, gGlassTint.a);

	// A clean vertical sheen, stronger on the top half.
	float Vertical = clamp(Pos.y / max(HalfSize.y, 1.0), -1.0, 1.0);
	Color += vec3(0.022) * (1.0 - Vertical * 0.5);

	// iOS-style rim: cool blue on top, warm cream underneath. This is the detail
	// that makes a translucent rectangle read as a physical piece of glass.
	float Border = smoothstep(1.35, 0.0, abs(Distance + 0.55));
	vec3 CoolRim = vec3(0.62, 0.82, 1.0);
	vec3 WarmRim = vec3(1.0, 0.88, 0.70);
	vec3 RimColor = mix(WarmRim, CoolRim, 0.5 + 0.5 * TopEdge);
	Color += RimColor * Border * (0.16 + 0.12 * TopEdge);

	FragClr = vec4(Color, Coverage * clamp(gGlassOpacity, 0.0, 1.0));
}
