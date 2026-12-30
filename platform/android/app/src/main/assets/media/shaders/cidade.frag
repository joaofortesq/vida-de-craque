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
  // frag_extra.z guarda o tipo da superficie: 0 textura inteira espelhada, 1 a 16 casa do mosaico de materiais,
  // 17 e 18 janela apagada e acesa, 19 vitrine, 20 predio ao longe, 64 a 191 lampada, 192 ou mais textura que se repete de verdade
  float cod = floor(frag_extra.z * 255.0 + 0.5);
  vec3 n = normalize(gl_FrontFacing ? frag_normal : -frag_normal);
  vec3 a = abs(n);
  vec3 v = normalize(frag_mundo - olho);
  vec2 uv = frag_texcoord, lado = vec2(1.0);
  float vidro = 0.0, vao = 1.0;
  bool inteira = cod > 191.5 || (cod > 19.5 && cod < 20.5);
  if (!inteira) {
    if (cod > 16.5 && cod < 19.5) { // atras do vidro: o comodo anda com o olhar e o recuo faz sombra em volta
      vidro = 1.0;
      vec2 casas = cod < 18.5 ? vec2(4.0) : vec2(1.0, 4.0);
      vec2 cel = floor(uv * casas), l = uv * casas - cel;
      float h = a.x > a.y ? v.y : v.x, f = max(a.x > a.y ? abs(v.x) : abs(v.y), 0.25);
      vec2 anda = clamp(vec2(h, v.z) / f, -1.2, 1.2) * (cod < 18.5 ? vec2(0.13, 0.13) : vec2(0.02, 0.05));
      vec2 q = cod < 18.5 ? 0.16 + l * 0.68 : vec2(l.x, 0.06 + l.y * 0.88);
      uv = (cel + clamp(q + anda, 0.012, 0.988)) / casas;
      if (cod < 18.5) vao = (0.30 + 0.70 * smoothstep(0.0, 0.30, 1.0 - l.y)) * (0.55 + 0.45 * smoothstep(0.0, 0.14, min(l.x, 1.0 - l.x)));
    } else { // azulejo espelhado: a emenda some sem precisar de textura continua
      vec2 volta = mod(uv, 2.0) - 1.0;
      uv = 1.0 - abs(volta);
      lado = -sign(volta);
      if (cod > 0.5 && cod < 16.5) uv = (vec2(mod(cod - 1.0, 4.0), floor((cod - 1.0) * 0.25)) + 0.02 + uv * 0.96) * 0.25;
    }
  }
  vec3 t = texture(map_albedo, uv).rgb;
  vec3 r = texture(map_normal, uv).rgb;
  vec3 c = t * t * frag_cor * vao;
  vec2 g = (r.rg * 2.0 - 1.0) * lado;
  float rug = clamp(r.b * frag_extra.x, 0.03, 1.0);

  vec3 d;
  if (a.z > 0.97) d = vec3(g.x, -g.y, 0.0);
  else if (a.z > 0.3) { vec2 s = normalize(n.xy); d = vec3(vec2(-s.y, s.x) * g.x - s * g.y, 0.0); } // agua do telhado: a telha desce pela inclinacao
  else d = a.x > a.y ? vec3(0.0, inteira || (cod > 0.5 && cod < 16.5) ? g.x : -g.x, g.y) : vec3(g.x, 0.0, g.y);

  if (a.z < 0.6) {
#ifdef VDC_CAMPO
    c *= mix(0.62, 1.0, smoothstep(-0.1, 1.1, frag_mundo.z));
#else
    if (frag_mundo.x > 200.0 || vidro > 0.5) c *= mix(0.72, 1.0, smoothstep(-0.1, 1.0, frag_mundo.z));
    else { // rua: respingo de chuva e terra no pe da parede, com a altura variando ao longo dela
      float u = frag_mundo.x + frag_mundo.y;
      float pe = smoothstep(1.15, 0.0, frag_mundo.z - (texture(map_illumination, vec2(u * 0.09, 0.37)).g - 0.5) * 1.6);
      c = mix(c, c * vec3(0.58, 0.50, 0.41), pe * (rug < 0.5 ? 0.45 : 0.75));
#ifndef VDC_LEVE
      if (cod > 191.5) { // escorrido fino, so em parede
        float esc = texture(map_illumination, vec2(u * 0.35, frag_mundo.z * 0.022)).b;
        c *= 1.0 - 0.17 * smoothstep(0.55, 0.85, esc) * smoothstep(0.2, 2.2, frag_mundo.z);
      }
#endif
    }
  } else if (n.z > 0.8 && frag_mundo.z < 0.3 && frag_mundo.x < 200.0) {
    vec2 q = texture(map_illumination, vec2(frag_mundo.x + 120.0, 92.0 - frag_mundo.y) / vec2(240.0, 184.0)).rg;
    c *= (1.0 - 0.5 * q.r) * (0.84 + q.g * 0.32);
#endif
  }
  c = max(mix(vec3(dot(c, vec3(0.3, 0.59, 0.11))), c, 1.15), vec3(0.0));

  if (rug < 0.4) { // vidro, lataria e agua devolvem o ceu
    vec3 q = reflect(v, n);
    float fr = 0.04 + 0.96 * pow(1.0 - clamp(-dot(v, n), 0.0, 1.0), 5.0);
    vec3 ceu = mix(vec3(0.62, 0.70, 0.78), vec3(0.16, 0.34, 0.66), smoothstep(-0.05, 0.6, q.z)) * (q.z < 0.0 ? 0.4 : 1.0);
    float k = clamp((fr + frag_extra.y * 0.35) * smoothstep(0.45, 0.06, rug), 0.0, 0.8);
    c = mix(c, ceu, k);
  }
  n = normalize(n + d);

  float liso = 1.0 - rug;
  stdout0 = vec4(c, liso * liso * 0.6 + frag_extra.y * 0.25);
  stdout1 = vec4(n * 0.5 + 0.5, (cod > 63.5 && cod < 191.5) || (vidro > 0.5 && cod > 17.5) || (cod > 19.5 && cod < 20.5 && r.b < 0.25) ? 1.0 : 0.06 + liso * liso * 0.6); // 1 = acende a noite
#ifdef VDC_CAMPO
  stdout2 = vec4(0.0, 0.0, 0.0, frag_extra.z > 0.25 && frag_extra.z < 0.75 ? 1.0 : 0.0);
#endif
}
