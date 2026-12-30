#version 300 es
precision highp float;

// Cidade: luz, sombra, neblina, ceu e acabamento em uma passada so.
// No estadio isso leva tres passadas em tela cheia; aqui era o que mais pesava no celular.
uniform sampler2D map_albedo;       // cor e brilho
uniform sampler2D map_normal;       // direcao da superficie e lisura
uniform highp sampler2D map_depth;
uniform mediump sampler2DShadow map_shadow;

uniform mat4 inverseProjectionViewMatrix;
uniform mat4 lightViewProjectionMatrix;
uniform vec2 tela;
uniform vec2 canto;
uniform vec2 usado;                 // parte das texturas que este quadro ocupou
uniform vec3 olho;
uniform float temSombra;
uniform vec3 solCor;
uniform vec3 solDir;
uniform float luzCeu;
uniform vec3 ceuFrente;
uniform vec3 ceuLado;
uniform vec3 ceuCima;
uniform vec2 sala;                  // dentro: centro da sala
uniform vec2 meia;                  // dentro: meia largura e meia profundidade; 0 = rua
uniform vec2 hora;                  // noite e poente, 0 a 1
uniform vec3 postes[5];             // lampadas acesas perto de quem joga
uniform vec3 pes[6];                // dentro: onde ha gente, para a sombra no piso
#ifdef VDC_CAMPO                    // o mesmo programa, compilado para o campo de futebol (ver OpenGLRenderer3D::PreparaCampo)
uniform vec2 refletor;              // x: a luz principal vem dos refletores; y: refletores ajudando o sol, 0 a 1
uniform float sobra;                // quanto a arquibancada escurece a noite
uniform float pontoSombra;          // tamanho de um ponto do mapa de sombra
#endif

layout(location = 0) out vec4 stdout0;

float ru(vec2 p) { return fract(sin(dot(p, vec2(41.3, 289.1))) * 4375.85); }
float rv(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(ru(i), ru(i + vec2(1, 0)), f.x), mix(ru(i + vec2(0, 1)), ru(i + vec2(1, 1)), f.x), f.y); }
vec3 Ceu(vec3 d) {
  float h = max(d.z, 0.0);
  vec3 c = mix(vec3(0.60, 0.72, 0.84), vec3(0.13, 0.32, 0.68), pow(h, 0.55));
  float s = max(dot(d, solDir), 0.0);
  c = mix(c, vec3(0.95, 0.52, 0.28), hora.y * pow(1.0 - h, 4.0) * (0.35 + 0.5 * s));
  c = mix(c, mix(vec3(0.035, 0.045, 0.09), vec3(0.006, 0.010, 0.030), pow(h, 0.5)), hora.x);
  c += vec3(1.0, 0.8, 0.5) * (pow(s, 900.0) * 3.0 + pow(s, 12.0) * 0.16 * (1.0 - hora.x)) * (1.0 - hora.x * 0.6);
  if (d.z > 0.03) {
    vec2 p = d.xy / (d.z + 0.12) * 1.3;
    float n = rv(p) * 0.55 + rv(p * 2.1 + 3.0) * 0.29 + rv(p * 4.3 + 7.0) * 0.16;
    c = mix(c, mix(mix(vec3(0.92, 0.93, 0.95), vec3(0.98, 0.66, 0.45), hora.y), vec3(0.03, 0.035, 0.055), hora.x), smoothstep(0.50, 0.78, n) * smoothstep(0.03, 0.2, d.z) * 0.85);
  }
  return c;
}

vec3 Acaba(vec3 c) {
  c = mix(vec3(dot(c, vec3(0.2125, 0.7154, 0.0721))), c, 0.95);
  c = clamp(c, 0.0, 1.0);
  c = c * 0.7 + (-cos(c * 3.14159265) * 0.5 + 0.5) * 0.3;
  return pow(c, vec3(1.0 / 2.2));
}

#ifdef VDC_CAMPO
// Curva suave contra o branco estourado: ate 'inicio' nada muda; acima dele o brilho sobe cada vez mais devagar e nunca chega a cortar
vec3 Compress(vec3 color, float inicio) {
  vec3 sobra = max(color - inicio, vec3(0.0));
  return min(color, vec3(inicio)) + (1.0 - inicio) * sobra / (sobra + (1.0 - inicio));
}

// Estadio: as contas de luz do campo (lighting.frag, ambient.frag e postprocess.frag) numa passada
void main(void) {
  vec2 uv = (gl_FragCoord.xy - canto) / tela;
  float prof = texture(map_depth, uv * usado).x;
  if (prof > 0.99999) {
    vec3 fio = texture(map_albedo, uv * usado).rgb;  // so a rede do gol pinta por cima do ceu
    stdout0 = vec4(Acaba(mix(Ceu(normalize(ceuFrente + ceuLado * (uv.x * 2.0 - 1.0) + ceuCima * (uv.y * 2.0 - 1.0))), vec3(mix(0.72, 0.30, hora.x)), min(fio.g * 1.1, 1.0))), 1.0);
    return;
  }
  vec4 q = inverseProjectionViewMatrix * vec4(vec3(uv, prof) * 2.0 - 1.0, 1.0);
  vec3 P = q.xyz / q.w;
  vec4 a = texture(map_albedo, uv * usado);
  vec4 b = texture(map_normal, uv * usado);
  vec3 n = normalize(b.xyz * 2.0 - 1.0);
  vec3 v = P - olho;
  float dist = length(v);

  float ndl = dot(solDir, n);
  float luz = max(ndl, 0.0) * 0.6 + pow(max(ndl * 0.5 + 0.5, 0.0), 1.7) * 0.4;
  vec3 brilho = solCor * pow(max(dot(reflect(v / dist, n), solDir), 0.0), max(b.w * 128.0, 1.0)) * a.w;
  float claro = 1.0;
  if (temSombra > 0.5) {
    vec4 s = lightViewProjectionMatrix * vec4(P, 1.0);
    vec2 borda = abs(s.xy - 0.5);
    if (max(borda.x, borda.y) < 0.498) {
      vec2 e = vec2(1.0, 0.45) * pontoSombra * mix(0.85, 1.9, smoothstep(12.0, 75.0, dist));
      vec3 p = vec3(s.xy, s.z - 0.0005);
#ifdef VDC_MINIMO
      claro = 0.5 * (texture(map_shadow, p + vec3(e, 0.0)) + texture(map_shadow, p - vec3(e, 0.0)));
#else
      claro = 0.25 * (texture(map_shadow, p + vec3(e, 0.0)) + texture(map_shadow, p - vec3(e, 0.0)) + texture(map_shadow, p + vec3(-e.y, e.x, 0.0)) + texture(map_shadow, p + vec3(e.y, -e.x, 0.0)));
#endif
    }
  }
  // os refletores apontam para o gramado: a arquibancada recebe so a sobra
  float fora = 1.0 - sobra * smoothstep(0.0, 26.0, max(abs(P.x) - 57.0, abs(P.y) - 38.0));
  fora *= 1.0 - 0.55 * smoothstep(105.0, 170.0, length(P.xy)) * refletor.x;  // a vizinhanca fica no escuro
  vec3 c = (a.rgb * luz * solCor * 2.0 + brilho) * (claro * 0.75 + 0.25) * mix(1.0, fora, refletor.x);
  c += a.rgb * vec3(1.90, 1.98, 2.10) * refletor.y * (n.z * 0.45 + 0.55) * fora;
  c += a.rgb * mix(vec3(0.62, 0.60, 0.56), vec3(0.86, 0.98, 1.2), n.z * 0.5 + 0.5) * luzCeu;
  if (b.w > 0.985) c = c * 0.45 + a.rgb * mix(0.35, 1.25, hora.x); // refletor, telao e placa de luz
  c = mix(c, mix(mix(vec3(0.66, 0.74, 0.82), vec3(0.80, 0.58, 0.44), hora.y * 0.7), vec3(0.05, 0.06, 0.10), hora.x), clamp((dist - 45.0) / 600.0, 0.0, 0.14));
  stdout0 = vec4(Acaba(Compress(c, 0.42)), 1.0);
}
#else
void main(void) {
  vec2 uv = (gl_FragCoord.xy - canto) / tela;
  float prof = texture(map_depth, uv * usado).x;
  if (prof > 0.99999) {
    vec3 d = normalize(ceuFrente + ceuLado * (uv.x * 2.0 - 1.0) + ceuCima * (uv.y * 2.0 - 1.0));
    stdout0 = vec4(Acaba(meia.x > 0.0 ? vec3(0.02) : Ceu(d)), 1.0);
    return;
  }
  vec4 q = inverseProjectionViewMatrix * vec4(vec3(uv, prof) * 2.0 - 1.0, 1.0);
  vec3 P = q.xyz / q.w;
  vec4 a = texture(map_albedo, uv * usado);
  vec4 b = texture(map_normal, uv * usado);
  vec3 n = normalize(b.xyz * 2.0 - 1.0);
  vec3 v = P - olho;
  float dist = length(v);
  vec3 c;

  if (meia.x > 0.0) { // luz de teto, com o canto da sala um pouco mais escuro
    if (b.w > 0.95) {
      c = a.rgb * 1.5;
    } else {
      vec3 soma = mix(vec3(0.30, 0.27, 0.23), vec3(0.46, 0.45, 0.42), n.z * 0.5 + 0.5);
      for (int i = 0; i < 2; i++) {
        vec3 l = vec3(sala.x + (float(i) - 0.5) * meia.x, sala.y, 2.85) - P;
        float d2 = dot(l, l);
        l *= inversesqrt(d2);
        float k = 1.0 / (1.0 + d2 * 0.055);
        soma += vec3(1.0, 0.93, 0.82) * (max(dot(n, l), 0.0) * 0.72 + 0.10) * k;
        soma += vec3(1.0, 0.93, 0.82) * pow(max(dot(reflect(v / dist, n), l), 0.0), 4.0 + b.w * 110.0) * a.w * k * 1.6;
      }
      if (n.z > 0.7 && P.z < 0.25) for (int i = 0; i < 6; i++) if (pes[i].z > 0.5) soma *= 1.0 - 0.5 * smoothstep(0.55, 0.08, distance(P.xy, pes[i].xy));
      vec2 borda = meia - abs(P.xy - sala);
      soma *= mix(0.72, 1.0, smoothstep(0.0, 0.9, min(borda.x, borda.y)));
      c = a.rgb * soma;
    }
  } else {
    float ndl = dot(solDir, n);
    float luz = max(ndl, 0.0) * 0.6 + pow(max(ndl * 0.5 + 0.5, 0.0), 1.7) * 0.4;
    vec3 brilho = solCor * pow(max(dot(reflect(v / dist, n), solDir), 0.0), max(b.w * 128.0, 1.0)) * a.w;
    float claro = 1.0;
    if (temSombra > 0.5) {
      vec4 s = lightViewProjectionMatrix * vec4(P + n * 0.09, 1.0); // um pouco para fora: sol baixo manchava lataria e toldo
      vec2 borda = abs(s.xy - 0.5);
      if (max(borda.x, borda.y) < 0.498) {
#ifdef VDC_LEVE
        claro = texture(map_shadow, vec3(s.xy, s.z - 0.002));
#else
        claro = 0.25 * (texture(map_shadow, vec3(s.xy + vec2(0.00033), s.z - 0.002)) + texture(map_shadow, vec3(s.xy + vec2(-0.00033, 0.00033), s.z - 0.002))
                      + texture(map_shadow, vec3(s.xy + vec2(0.00033, -0.00033), s.z - 0.002)) + texture(map_shadow, vec3(s.xy - vec2(0.00033), s.z - 0.002)));
#endif
      }
    }
    c = (a.rgb * luz * solCor * 2.0 + brilho) * (claro * 0.75 + 0.25);
    c += a.rgb * mix(vec3(0.62, 0.56, 0.48), vec3(0.86, 0.98, 1.2), b.z) * luzCeu;
    if (hora.x > 0.02) {
      vec3 soma = vec3(0.0);
      for (int i = 0; i < 5; i++) {
        vec3 l = postes[i] - P;
        float d2 = dot(l, l);
        l *= inversesqrt(d2);
        soma += vec3(1.0, 0.74, 0.42) * (max(dot(n, l), 0.0) * 0.85 + 0.15) * smoothstep(300.0, 0.0, d2) * 2.6 / (1.0 + d2 * 0.022);
      }
      c += a.rgb * soma * hora.x;
      if (b.w > 0.985) c += a.rgb * vec3(2.5, 1.85, 1.1) * hora.x; // janela com gente em casa, vitrine e lampada
    }
    c = mix(c, mix(mix(vec3(0.60, 0.70, 0.80), vec3(0.80, 0.55, 0.40), hora.y * 0.7), vec3(0.03, 0.04, 0.075), hora.x), clamp((dist - 25.0) / 260.0, 0.0, 0.55));
  }
  stdout0 = vec4(Acaba(c), 1.0);
}
#endif
