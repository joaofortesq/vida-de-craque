#version 300 es
precision highp float;

uniform sampler2D map_albedo;  // folha de pessoas (longe) ou roupas e rostos (perto)
uniform sampler2D map_normal;  // longe: R tom da camisa, G pele, B tom da calca
uniform vec3 materialparams;   // z: -7 longe, -8 perto

in vec2 frag_texcoord;
in vec3 frag_normal;
in vec3 frag_camisa;
in vec3 frag_calca;
in vec3 frag_extra;

layout(location = 0) out vec4 stdout0;
layout(location = 1) out vec4 stdout1;
layout(location = 2) out vec4 stdout2;

void main(void) {
  vec4 t = texture(map_albedo, frag_texcoord);
  vec3 c = t.rgb * t.rgb;
  if (materialparams.z > -7.5) {
    if (t.a < 0.38) discard;
    vec3 m = texture(map_normal, frag_texcoord).rgb;
    c = mix(c, frag_camisa * m.r * m.r * 4.0, smoothstep(0.03, 0.10, m.r) * frag_extra.z);
    if (frag_calca.r >= 0.0) c = mix(c, frag_calca * m.b * m.b * 4.0, smoothstep(0.03, 0.10, m.b));
    c *= mix(vec3(1.0), mix(vec3(0.62, 0.52, 0.46), vec3(1.14, 1.06, 1.0), frag_extra.x), smoothstep(0.25, 0.6, m.g));
  } else {
    if (t.a < 0.42) discard;
    float l = dot(t.rgb, vec3(0.33));
    c = mix(c, frag_camisa * (0.45 + l * 1.1), smoothstep(0.42, 0.58, frag_extra.z));
  }
  stdout0 = vec4(c * frag_extra.y, 0.02);
  stdout1 = vec4(normalize(gl_FrontFacing || materialparams.z > -7.5 ? frag_normal : -frag_normal) * 0.5 + 0.5, 0.08);
  stdout2 = vec4(0.0);
}
