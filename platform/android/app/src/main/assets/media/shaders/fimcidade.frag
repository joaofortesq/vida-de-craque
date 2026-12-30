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

#if defined(VDC_CAMPO) && defined(VDC_NOITE)
uniform vec3 halo[4];               // brilho em volta dos refletores: lugar na tela e tamanho; 0 = apagado ou fora da vista
#endif

layout(location = 0) out vec4 stdout0;

// Chuva: gotas em volta da camera, presas ao mundo (nao a tela). Cada camada fica a uma distancia; o que esta na frente dela a esconde
// Chuva, bordas e refletores sao variantes do programa (OpenGLRenderer3D::Variante): quem nao usa nao carrega nem a conta
#ifdef VDC_CHUVA
uniform vec3 chuva;                 // forca, segundos, camadas (0 a 3)
uniform float chuvaClara;           // claridade das gotas: de noite sao mais apagadas
#else
const vec3 chuva = vec3(0.0);
const float chuvaClara = 1.0;
#endif
float ruc(vec2 p) { vec3 q = fract(vec3(p.xyx) * 0.1031); q += dot(q, q.yzx + 33.33); return fract((q.x + q.y) * q.z); }
float Chuva(vec3 d, float longe) {
  float s = 0.0, a = atan(d.y, d.x) * 0.15915494, inc = clamp(d.z / max(length(d.xy), 0.25), -3.0, 3.0);
  for (int i = 0; i < 3; i++) {
    float fi = float(i);
    if (fi >= chuva.z) break;
    float R = 3.2 + fi * fi * 3.4 + fi * 3.0;
    if (longe < R) break;
    float N = 150.0 + 130.0 * fi, z = inc * R;
    float x = (a + z * 0.0045 / R) * N, col = floor(x), h = ruc(vec2(col, 7.0 + fi * 31.0));
    float y = (z + chuva.y * (8.5 + 2.5 * h)) / 2.1 + h * 11.0, cel = floor(y);
    float g = ruc(vec2(col + cel * 17.0, 3.0 + fi));
    if (g > chuva.x * 0.62) continue;
    float fx = abs(fract(x) - 0.25 - g * 0.8), fy = y - cel;
    s += smoothstep(0.085, 0.0, fx) * smoothstep(0.0, 0.05, fy) * smoothstep(0.30, 0.06, fy) * (0.75 - 0.16 * fi);
  }
  return min(s, 1.0);
}

// Bordas lisas antes da luz: olha os quatro cantos do ponto na textura de cor e, onde ha degrau, mistura ao longo dele.
// 'vazio' volta com quanto do vizinho e ceu. O ruido do gramado fica abaixo do limite e nao e borrado
vec3 Raiz(vec2 p) { return sqrt(max(texture(map_albedo, p).rgb, vec3(0.0))); }  // no olho, e nao na luz: senao o claro come o escuro
vec4 Pinta(vec2 p, out float vazio) {
  vec4 m = texture(map_albedo, p);
  vazio = 0.0;
#ifdef VDC_BORDAS
  vec2 e = usado / tela;
  const vec3 k = vec3(0.52, 0.18, 0.50);  // vermelho e azul pesam mais: o gramado quase nao tem, entao o ruido dele nao conta como borda
  float a = dot(Raiz(p + vec2(-e.x, -e.y)), k), b = dot(Raiz(p + vec2(e.x, -e.y)), k), c = dot(Raiz(p + vec2(-e.x, e.y)), k), d = dot(Raiz(p + e), k), l = dot(sqrt(m.rgb), k);
  vec4 q = vec4(a, b, c, d);
  vazio = dot(vec4(lessThan(q, vec4(0.02))), vec4(0.25));
  if (vazio > 0.0) return m;
  float alto = max(l, max(max(a, b), max(c, d))), baixo = min(l, min(min(a, b), min(c, d)));
  if (alto - baixo < max(0.05, alto * 0.16)) return m;
  vec2 dir = vec2(-((a + b) - (c + d)), (a + c) - (b + d));
  dir = clamp(dir / (min(abs(dir.x), abs(dir.y)) + max((a + b + c + d) * 0.02, 0.001)), -8.0, 8.0) * e;
  vec3 x = 0.5 * (Raiz(p - dir * 0.1667) + Raiz(p + dir * 0.1667));
  vec3 y = x * 0.5 + 0.25 * (Raiz(p - dir * 0.5) + Raiz(p + dir * 0.5));
  float ly = dot(y, k);
  y = ly < baixo || ly > alto ? x : y;
  m.rgb = y * y;
#endif
  return m;
}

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
    if (chuva.x > 0.0) c = mix(c, mix(vec3(0.40, 0.44, 0.49), vec3(0.022, 0.026, 0.038), hora.x) * (0.80 + 0.4 * n), min(chuva.x * 1.6, 0.94));
  } else if (chuva.x > 0.0) c = mix(c, mix(vec3(0.46, 0.50, 0.55), vec3(0.03, 0.034, 0.046), hora.x), min(chuva.x * 1.6, 0.94));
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

// Claridade em volta dos refletores acesos, mais larga com chuva
vec3 Halo(vec2 uv) {
  float s = 0.0;
#ifdef VDC_NOITE
  for (int i = 0; i < 4; i++) if (halo[i].z > 0.0) { vec2 q = (uv - halo[i].xy) * vec2(tela.x / tela.y, 1.0) / halo[i].z; float r = dot(q, q); s += 0.75 * hora.x * (0.55 / (1.0 + r * 26.0) + 0.16 * pow(max(1.0 - r, 0.0), 2.0)); }
#endif
  return vec3(0.86, 0.93, 1.0) * s;
}

// Estadio: as contas de luz do campo (lighting.frag, ambient.frag e postprocess.frag) numa passada
void main(void) {
  vec2 uv = (gl_FragCoord.xy - canto) / tela;
  float prof = texture(map_depth, uv * usado).x;
  if (prof > 0.99999) {
    vec3 fio = texture(map_albedo, uv * usado).rgb, d = normalize(ceuFrente + ceuLado * (uv.x * 2.0 - 1.0) + ceuCima * (uv.y * 2.0 - 1.0));  // so a rede do gol pinta por cima do ceu
    vec3 f = Acaba(mix(Ceu(d), vec3(mix(0.72, 0.30, hora.x)), min(fio.g * 1.1, 1.0)));
    if (hora.x > 0.4) f += Halo(uv);
    if (chuva.z > 0.0) f = mix(f, vec3(0.74, 0.79, 0.85) * chuvaClara, Chuva(d, 999.0) * 0.42);
    stdout0 = vec4(f, 1.0);
    return;
  }
  vec4 q = inverseProjectionViewMatrix * vec4(vec3(uv, prof) * 2.0 - 1.0, 1.0);
  vec3 P = q.xyz / q.w;
  float vazio;
  vec4 a = Pinta(uv * usado, vazio);
  vec4 b = texture(map_normal, uv * usado);
  vec3 n = normalize(b.xyz * 2.0 - 1.0);
  vec3 v = P - olho;
  float dist = length(v);

  float molha = chuva.x * step(0.9, n.z) * step(P.z, 0.25);
  a.rgb *= 1.0 - 0.20 * molha;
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
  if (chuva.x > 0.0) { // grama molhada devolve o ceu de lado, e a noite os refletores
    float raso = pow(1.0 - clamp(-v.z / dist, 0.0, 1.0), 4.0);
    c += molha * raso * mix(vec3(0.13, 0.15, 0.17), vec3(0.10, 0.12, 0.14), hora.x);
#ifndef VDC_MINIMO
    if (molha > 0.0 && dist < 26.0) { // respingo: um pontinho claro que abre e some
      vec2 g = P.xy * 2.6 + 0.5; float t = chuva.y * 3.2 + ruc(floor(g)) * 9.0; vec2 o = fract(g) - 0.5 - (vec2(ruc(floor(g) + floor(t)), ruc(floor(g).yx - floor(t))) - 0.5) * 0.7;
      float f = fract(t), rr = length(o * vec2(1.0, 1.0)); c += chuva.x * 0.16 * smoothstep(0.035, 0.0, abs(rr - f * 0.14)) * (1.0 - f) * smoothstep(26.0, 12.0, dist);
    }
#endif
  }
  c = mix(c, mix(mix(vec3(0.66, 0.74, 0.82), vec3(0.80, 0.58, 0.44), hora.y * 0.7), vec3(0.05, 0.06, 0.10), hora.x), clamp((dist - 45.0) / 600.0, 0.0, 0.14));
  if (chuva.x > 0.0) c = mix(c, mix(vec3(0.42, 0.46, 0.50), vec3(0.06, 0.07, 0.09), hora.x), chuva.x * smoothstep(20.0, 260.0, dist) * 0.55);
#ifdef VDC_NOITE
  if (hora.x > 0.4) c = mix(c, min(c, 1.0) * min(c, 1.0) * (3.0 - 2.0 * min(c, 1.0)) * 1.06 + max(c - 1.0, 0.0), 0.30 * hora.x * refletor.x);  // luz dura de refletor: claros mais claros, escuros mais escuros
#endif
  vec3 f = Acaba(Compress(c, 0.42));
  if (vazio > 0.0) f = mix(f, Acaba(Ceu(v / dist)), vazio * 0.5);
  if (hora.x > 0.4) f += Halo(uv) * 0.55;
  if (chuva.z > 0.0) f = mix(f, vec3(0.74, 0.79, 0.85) * chuvaClara, Chuva(v / dist, dist) * 0.42);
  stdout0 = vec4(f, 1.0);
}
#else
void main(void) {
  vec2 uv = (gl_FragCoord.xy - canto) / tela;
  float prof = texture(map_depth, uv * usado).x;
  if (prof > 0.99999) {
    vec3 d = normalize(ceuFrente + ceuLado * (uv.x * 2.0 - 1.0) + ceuCima * (uv.y * 2.0 - 1.0));
    vec3 f = Acaba(meia.x > 0.0 ? vec3(0.02) : Ceu(d));
    if (chuva.z > 0.0) f = mix(f, vec3(0.74, 0.79, 0.85) * chuvaClara, Chuva(d, 999.0) * 0.42);
    stdout0 = vec4(f, 1.0);
    return;
  }
  vec4 q = inverseProjectionViewMatrix * vec4(vec3(uv, prof) * 2.0 - 1.0, 1.0);
  vec3 P = q.xyz / q.w;
  float vazio;
  vec4 a = Pinta(uv * usado, vazio);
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
    if (chuva.x > 0.0) { // rua molhada
      float molha = chuva.x * step(0.9, n.z) * step(P.z, 0.3);
      c *= 1.0 - 0.28 * molha;
      c += molha * pow(1.0 - clamp(-v.z / dist, 0.0, 1.0), 4.0) * mix(vec3(0.22, 0.25, 0.28), vec3(0.05, 0.05, 0.05), hora.x);
      c = mix(c, mix(vec3(0.42, 0.46, 0.50), vec3(0.03, 0.035, 0.05), hora.x), chuva.x * smoothstep(15.0, 200.0, dist) * 0.45);
    }
    c = mix(c, mix(mix(vec3(0.60, 0.70, 0.80), vec3(0.80, 0.55, 0.40), hora.y * 0.7), vec3(0.03, 0.04, 0.075), hora.x), clamp((dist - 25.0) / 260.0, 0.0, 0.55));
  }
  vec3 f = Acaba(c);
  if (vazio > 0.0 && meia.x <= 0.0) f = mix(f, Acaba(Ceu(v / dist)), vazio * 0.5);
  if (chuva.z > 0.0) f = mix(f, vec3(0.74, 0.79, 0.85) * chuvaClara, Chuva(v / dist, dist) * 0.42);
  stdout0 = vec4(f, 1.0);
}
#endif
