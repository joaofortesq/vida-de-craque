#version 300 es
precision highp float;

// Torcida: a pose de cada pessoa sai daqui, sem esqueleto e sem conta no processador.
// De longe: 2 triangulos com a foto da pessoa. De perto (texcoord.z < 0): malha simples, com o caminho de cada ponto ate as poses de festa e palmas.
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;
uniform vec3 olho;
uniform vec3 agora;    // tempo em segundos, agito da partida (0 a 1), sem uso
uniform vec3 gol;      // segundos desde o gol, de que lado (0 casa, 1 visitante), sem uso
uniform vec3 susto;    // segundos desde a bola perigosa, de que lado ela era, sem uso

in vec4 position;      // longe: os pes da pessoa; perto: o ponto da malha
in vec3 normal;        // longe: para onde a pessoa olha e o tamanho dela
in vec3 texcoord;      // longe: canto da folha e coluna; perto: textura e -1 corpo, -2 camisa (a fracao e a altura no corpo)
in vec3 tangent;       // longe: 1 se esta em pe; perto: caminho ate a festa
in vec3 bitangent;     // perto: caminho ate as palmas
in vec3 boneIndices;   // cor da camisa; vermelho negativo = a roupa da foto
in vec3 boneWeights;   // semente, lado da torcida, claridade do lugar

out vec2 frag_texcoord;
out vec3 frag_normal;
out vec3 frag_camisa;
out vec3 frag_calca;
out vec3 frag_extra;   // tom de pele, claridade, usa a cor da camisa

float sorte(float s, float k) { return fract(sin(s * 78.233 + k * 12.9898) * 437.585); }
float janela(float t, float a, float b) { return smoothstep(a, a + 0.25, t) * (1.0 - smoothstep(b, b + 0.7, t)); }

void main(void) {
  float s = boneWeights.x, s2 = sorte(s, 1.0), s3 = sorte(s, 2.0), s4 = sorte(s, 3.0), t = agora.x;
  bool meu = abs(boneWeights.y - gol.y) < 0.5;
  // cada um percebe o gol num instante e se cansa em outro
  float festa = meu && s3 < 0.90 ? janela(gol.x, 0.10 + s2 * s2 * 1.5, 5.0 + s4 * 7.0) : 0.0;
  float triste = !meu && s3 < 0.40 ? janela(gol.x, 0.3 + s2, 3.0 + s4 * 3.0) : 0.0;          // maos na cabeca
  float murcho = !meu && s3 >= 0.40 ? janela(gol.x, 0.5 + s2 * 1.4, 6.0 + s4 * 8.0) : 0.0;     // o resto desanima: ombros caidos, balanca a cabeca
  float protesto = murcho * step(0.72, s3) * step(0.45, sorte(s, 5.0));                         // e uns poucos reclamam com o braco
  float quase = s4 < 0.60 && abs(boneWeights.y - susto.y) < 0.5 ? janela(susto.x, 0.05 + s2 * 0.5, 0.9 + s3 * 1.4) : 0.0;
  float palma = step(fract(t * (0.013 + s2 * 0.010) + s * 7.0), 0.03 + 0.13 * agora.y);
  float levanta = step(fract(t * (0.009 + s3 * 0.008) + s * 3.0), 0.02 + 0.10 * agora.y);
  float pulo = abs(sin(t * (4.6 + 2.2 * s2) + s * 6.28)) * (s4 < 0.72 ? 0.12 + 0.14 * sorte(s, 6.0) : 0.04) * festa;
  float onda = sin(t * (0.55 + 0.5 * s2) + s * 9.0), canto = agora.y * step(0.55, sorte(s, 7.0)) * (1.0 - max(murcho, triste));  // peso de uma perna para a outra; quem canta balanca mais
  frag_extra = vec3(sorte(s, 4.0), boneWeights.z, boneIndices.x < 0.0 ? 0.0 : 1.0);
  frag_camisa = max(boneIndices, vec3(0.0));
  frag_calca = s2 < 0.30 ? vec3(-1.0) : s2 < 0.55 ? vec3(0.05, 0.09, 0.20) : s2 < 0.72 ? vec3(0.025, 0.026, 0.032) : s2 < 0.86 ? vec3(0.30, 0.23, 0.14) : vec3(0.20, 0.21, 0.23);

  vec3 p;
  if (texcoord.z < 0.0) {
    float bate = 0.55 + 0.45 * sin(t * (9.0 + s2 * 4.0) + s * 6.28);
    float f = max(festa * (0.80 + 0.20 * sin(t * (6.0 + 3.0 * s3) + s * 6.28)), max(quase, triste * 0.62) * 0.75);
    f = max(f, protesto * (0.34 + 0.26 * sin(t * (5.0 + 2.0 * s2) + s * 6.28)));
    float alto = fract(-texcoord.z) * 2.5;   // altura do ponto no corpo, 0 no pe e 1 na cabeca
    vec2 d = normalize(olho.xy - position.xy); vec3 lado = vec3(-d.y, d.x, 0.0);
    p = position.xyz + tangent * f + bitangent * (palma * bate * (1.0 - f)) + vec3(0.0, 0.0, pulo);
    p += lado * (0.022 * onda + 0.07 * canto * sin(t * 2.6 + s2 * 1.5) + 0.05 * festa * sin(t * (2.0 + s3) + s * 5.0) + 0.018 * murcho * smoothstep(0.80, 0.95, alto) * sin(t * 4.0 + s * 9.0)) * alto;
    p.z -= 0.06 * murcho * alto * alto;
    frag_texcoord = texcoord.xy;
    frag_normal = normal;
    frag_extra.z *= texcoord.z < -1.5 ? 1.0 : 0.0;
  } else {
    float pose = tangent.x > 0.5 ? (s2 < 0.35 ? 7.0 : 1.0) : 0.0;
    float troca = step(0.5, fract(t * (1.9 + s) + s3));
    if (levanta > 0.5) pose = max(pose, 1.0);
    if (palma > 0.5) pose = 2.0 + troca;
    if (max(triste, quase) > 0.5) pose = 6.0;
    if (protesto > 0.5 && fract(t * (0.35 + 0.3 * s2) + s) < 0.45) pose = 1.0 + 4.0 * step(0.5, fract(t * 1.1 + s2));
    if (festa > 0.5) pose = 4.0 + step(0.5, fract(t * (0.9 + s2 * 1.3) + s));
    vec2 d = normalize(mix(normal.xy, normalize(olho.xy - position.xy), 0.62));
    vec3 lado = vec3(-d.y, d.x, 0.0);
    float u = texcoord.x, v = texcoord.y;
    p = position.xyz - vec3(0.0, 0.0, v * 2.2) + (lado * (u - 0.5) * 1.24 + vec3(0.0, 0.0, v * 2.48)) * normal.z + vec3(0.0, 0.0, pulo);
    p += lado * (0.035 * onda + 0.075 * canto * sin(t * 2.6 + s2 * 1.5) + 0.05 * festa * sin(t * (2.0 + s3) + s * 5.0)) * v;
    p.z -= 0.085 * murcho * v; p.xy += d * 0.10 * murcho * v;
    if (s4 > 0.5) u = 1.0 - u;
    frag_texcoord = vec2((texcoord.z + 0.03 + u * 0.94) / 16.0, (pose + 0.995 - v * 0.985) / 8.0);
    frag_normal = normalize(vec3(d, 0.55) + lado * (texcoord.x - 0.5) * 1.5);
  }
  gl_Position = projectionMatrix * viewMatrix * vec4(p, 1.0);
}
