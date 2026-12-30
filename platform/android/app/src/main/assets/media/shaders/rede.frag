#version 300 es
precision highp float;

// Fio com largura de verdade de perto e nunca menor que um ponto da tela de longe; o que sobra vira transparencia leve.
// Sai misturado na cor da cena, sem gravar profundidade: nao serrilha e nao vira parede.
in vec2 frag_malha;
in vec2 frag_pano;

layout(location = 0) out vec4 stdout0;
layout(location = 1) out vec4 stdout1;
layout(location = 2) out vec4 stdout2;

float fio(vec2 dist, vec2 px, float meia) { vec2 l = max(vec2(meia), px * 0.55); vec2 k = clamp((l - dist) / px + 0.5, 0.0, 1.0) * min(vec2(1.0), meia / (px * 0.55) + 0.42); return max(k.x, k.y); }

void main(void) {
  vec2 px = max(vec2(length(vec2(dFdx(frag_malha.x), dFdy(frag_malha.x))), length(vec2(dFdx(frag_malha.y), dFdy(frag_malha.y)))), vec2(0.0005));
  vec2 perto = 0.5 - abs(fract(frag_malha) - 0.5);
  float no = clamp((0.075 - length(perto)) / max(px.x, px.y) + 0.5, 0.0, 1.0);
  float malha = max(fio(perto, px, 0.030), no * 0.9);
  float longe = smoothstep(0.30, 0.75, max(px.x, px.y));          // as malhas ficaram menores que a tela mostra: tom medio, sem ondas
  malha = mix(malha, 0.15, longe);
  vec2 borda = min(frag_malha, frag_pano - frag_malha);
  float k = max(malha, fio(max(borda, vec2(0.0)), px, 0.11));
  if (k < 0.03) discard;
  stdout0 = vec4(vec3(0.84, 0.85, 0.84), k * 0.88);
  stdout1 = vec4(0.5, 0.5, 0.86, k * 0.55);
  stdout2 = vec4(0.0, 0.0, 0.0, k);
}
