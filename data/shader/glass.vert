uniform vec4 gGlassRect; // x, y, width and height of the panel, in UI pixels
uniform vec2 gGlassOrigin; // top left corner of the mapped UI screen, in UI pixels
uniform vec2 gGlassScreen; // size of the mapped UI screen, in UI pixels

out vec2 vLocal; // position inside the panel, in UI pixels

void main()
{
	// (0, 0) (1, 0) (0, 1) (1, 1) as a triangle strip
	vec2 Corner = vec2(float(gl_VertexID & 1), float(gl_VertexID >> 1));
	vLocal = Corner * gGlassRect.zw;

	vec2 Pixel = gGlassRect.xy + vLocal;
	vec2 Relative = Pixel - gGlassOrigin;
	vec2 Ndc = vec2(Relative.x / gGlassScreen.x, 1.0 - Relative.y / gGlassScreen.y) * 2.0 - 1.0;
	gl_Position = vec4(Ndc, 0.0, 1.0);
}
