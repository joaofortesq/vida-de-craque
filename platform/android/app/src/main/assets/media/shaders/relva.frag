#version 300 es
precision highp float;

// Gramado: a textura grande (feita em proceduralpitch.cpp) da cor, uso e faixas; a pequena da as folhas de perto.
// De longe a pequena vira cinza medio sozinha, pelos niveis menores, e nao ha troca visivel nem cintilacao.
uniform sampler2D map_albedo;        // cor da grama; alfa = quanto de terra aparece
uniform sampler2D map_normal;        // faixas do corte
uniform sampler2D map_illumination;  // R folha, G inclinacao, B terra, A tufo ou falha
uniform vec3 olho;
uniform vec3 relva;                  // forca das linhas, contraste das folhas, brilho das faixas
uniform vec3 barro;                  // cor da terra

in vec3 frag_mundo;
in vec2 frag_texcoord;

layout(location = 0) out vec4 stdout0;
layout(location = 1) out vec4 stdout1;
layout(location = 2) out vec4 stdout2;

float retangulo(vec2 p, vec2 m) { vec2 d = abs(p) - m; return abs(max(d.x, d.y)); }

// distancia ate a linha branca mais proxima, em metros
float linhas(vec2 q) {
  vec2 p = abs(q);
  float d = retangulo(p, vec2(55.0, 36.0));                       // contorno
  if (p.x < 10.0) {
    float r = length(p);
    d = min(d, min(max(p.x, p.y - 36.0), abs(r - 9.15)));         // meio e circulo central
    d = min(d, r - 0.05);
  } else if (p.x > 34.0) {
    vec2 g = vec2(55.0 - p.x, p.y);
    if (g.x > -0.2) {
      d = min(d, min(retangulo(g, vec2(16.5, 20.15)), retangulo(g, vec2(5.5, 9.16))));
      float m = length(g - vec2(11.0, 0.0));
      d = min(d, m - 0.05);                                       // marca do penalti
      if (g.x > 16.5) d = min(d, abs(m - 9.15));                  // meia-lua
      d = min(d, max(abs(length(g - vec2(0.0, 36.0)) - 1.0), g.y - 36.0));  // escanteio
    }
  }
  return d;
}

void main(void) {
  vec2 P = frag_mundo.xy;
  vec4 cor = texture(map_albedo, frag_texcoord);
  vec3 n = texture(map_normal, frag_texcoord).xyz * 2.0 - 1.0;
  vec4 a = texture(map_illumination, P * 0.52);
#ifdef VDC_LEVE   // Leve e Media: esta leitura sozinha custava de 5 a 9% do quadro
  vec4 b = vec4(0.5);
#else
  vec4 b = texture(map_illumination, vec2(P.x * 0.8 - P.y * 0.6, P.x * 0.6 + P.y * 0.8) * 0.117);  // a mesma folha, girada e maior: quebra a repeticao
#endif
  vec3 v = frag_mundo - olho;
  float dist = length(v);
  float decima = abs(v.z) / dist;

  float tufo = (a.a - 0.5) * 0.75 + (b.a - 0.5) * 0.45;
  float terra = smoothstep(0.34, 0.66, cor.a + tufo * (0.35 + cor.a));
  float folha = 1.0 + ((a.r - 0.5) * 1.35 + (b.r - 0.5) * 0.22 + (b.a - 0.5) * 0.16) * relva.y;
  vec3 g = cor.rgb * folha;
  g *= mix(vec3(1.0), vec3(1.07, 1.01, 0.86), clamp((a.r - 0.55) * 2.2 * relva.y, 0.0, 1.0));      // ponta mais seca
  g *= 1.0 + dot(n.xy, normalize(v.xy + vec2(0.0001))) * relva.z;                                    // faixa clara quando a folha deita para longe de quem olha
  g *= mix(1.05, 0.90, decima * decima);                                                             // de cima se ve o fundo entre as folhas
  vec3 s = barro * (1.0 + (a.b - 0.5) * 1.5 + (b.b - 0.5) * 0.9);
  vec3 c = mix(g, s, terra);

  float px = max(length(vec2(length(dFdx(P)), length(dFdy(P)))) * 0.75, 0.004);
  float d = linhas(P);
  float cal = clamp((0.06 - d) / px + 0.5, 0.0, 1.0) * min(1.0, 0.12 / px * 0.9);
  cal *= relva.x * (1.0 - 0.45 * terra * relva.y) * clamp(0.92 + tufo * 0.8 + (a.r - 0.5) * 0.9, 0.0, 1.0);
  c = mix(c, vec3(0.80, 0.81, 0.76), cal);

  n.xy = n.xy * (1.0 - terra) + (a.rg - 0.5) * 0.5 * relva.y;
  stdout0 = vec4(c, 0.035 * (1.0 - terra));
  stdout1 = vec4(normalize(n) * 0.5 + 0.5, 0.12);
  stdout2 = vec4(0.0);
}
