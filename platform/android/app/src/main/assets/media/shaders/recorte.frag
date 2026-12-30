#version 300 es
precision highp float;

// Folhas e letreiros: textura com recorte e tinta por vertice
uniform sampler2D map_albedo;

in vec3 frag_normal;
in vec2 frag_texcoord;
in vec3 frag_cor;
in vec3 frag_extra;

layout(location = 0) out vec4 stdout0;
layout(location = 1) out vec4 stdout1;
#ifdef VDC_CAMPO
layout(location = 2) out vec4 stdout2;
#endif

void main(void) {
  vec4 t = texture(map_albedo, frag_texcoord);
  if (t.a < 0.42) discard;
  stdout0 = vec4(t.rgb * t.rgb * frag_cor, 0.02);
  stdout1 = vec4(normalize(frag_normal) * 0.5 + 0.5, frag_extra.y > 1.5 ? 1.0 : 0.1); // tela de fliperama acende sozinha
#ifdef VDC_CAMPO
  stdout2 = vec4(0.0);
#endif
}
