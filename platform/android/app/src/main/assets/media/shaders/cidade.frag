#version 300 es
precision highp float;

uniform sampler2D map_albedo;       // desenho da superficie (raiz da cor linear)
uniform sampler2D map_normal;       // RG: relevo, B: aspereza
uniform sampler2D map_illumination; // chao da cidade: R sombra de contato, G manchas grandes
uniform vec3 olho;

in vec3 frag_mundo;
in vec3 frag_normal;
in vec2 frag_texcoord;
in vec3 frag_cor;
in vec3 frag_extra;

layout(location = 0) out vec4 stdout0;
layout(location = 1) out vec4 stdout1;
#ifdef VDC_CAMPO  // cenarios de futebol: mesma pintura, sem a sombra do chao da cidade
layout(location = 2) out vec4 stdout2;
#endif

void main(void) {
  // azulejo espelhado: a emenda some sem precisar de textura continua
  vec2 volta = mod(frag_texcoord, 2.0) - 1.0;
  vec2 uv = frag_extra.z > 0.75 ? frag_texcoord : 1.0 - abs(volta);
  vec2 lado = frag_extra.z > 0.75 ? vec2(1.0) : -sign(volta);
  vec3 t = texture(map_albedo, uv).rgb;
  vec3 r = texture(map_normal, uv).rgb;
  vec3 c = t * t * frag_cor;
  vec2 g = (r.rg * 2.0 - 1.0) * lado;
  float rug = clamp(r.b * frag_extra.x, 0.03, 1.0);

  vec3 n = normalize(gl_FrontFacing ? frag_normal : -frag_normal);
  vec3 a = abs(n);
  vec3 d = a.z > max(a.x, a.y) * 0.9 ? vec3(g.x, -g.y, 0.0) : a.x > a.y ? vec3(0.0, -g.x, g.y) : vec3(g.x, 0.0, g.y);

  if (a.z < 0.6) {
    c *= mix(0.62, 1.0, smoothstep(-0.1, 1.1, frag_mundo.z));
#ifndef VDC_CAMPO
  } else if (n.z > 0.8 && frag_mundo.z < 0.3 && frag_mundo.x < 200.0) {
    vec2 q = texture(map_illumination, vec2(frag_mundo.x + 120.0, 92.0 - frag_mundo.y) / vec2(240.0, 184.0)).rg;
    c *= (1.0 - 0.5 * q.r) * (0.84 + q.g * 0.32);
#endif
  }
  c = max(mix(vec3(dot(c, vec3(0.3, 0.59, 0.11))), c, 1.15), vec3(0.0));

  if (rug < 0.4) { // vidro, lataria e agua devolvem o ceu
    vec3 v = normalize(frag_mundo - olho);
    vec3 q = reflect(v, n);
    float fr = 0.04 + 0.96 * pow(1.0 - clamp(-dot(v, n), 0.0, 1.0), 5.0);
    vec3 ceu = mix(vec3(0.62, 0.70, 0.78), vec3(0.16, 0.34, 0.66), smoothstep(-0.05, 0.6, q.z)) * (q.z < 0.0 ? 0.4 : 1.0);
    float k = clamp((fr + frag_extra.y * 0.35) * smoothstep(0.45, 0.06, rug), 0.0, 0.8);
    c = mix(c, ceu, k);
  }
  n = normalize(n + d);

  float liso = 1.0 - rug;
  stdout0 = vec4(c, liso * liso * 0.6 + frag_extra.y * 0.25);
  stdout1 = vec4(n * 0.5 + 0.5, frag_extra.z > 0.25 && frag_extra.z < 0.75 ? 1.0 : 0.06 + liso * liso * 0.6); // 1 = lampada
#ifdef VDC_CAMPO
  stdout2 = vec4(0.0, 0.0, 0.0, frag_extra.z > 0.25 && frag_extra.z < 0.75 ? 1.0 : 0.0);
#endif
}
