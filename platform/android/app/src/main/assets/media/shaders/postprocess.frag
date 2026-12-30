#version 300 es
precision highp float;

#pragma optimize(on)

uniform sampler2D map_accumulation; // 0
uniform sampler2D map_modifier;     // 1
uniform highp sampler2D map_depth;        // 2

uniform float contextWidth;
uniform float contextHeight;
uniform float contextX;
uniform float contextY;

uniform vec2 cameraClip;

uniform float fogScale;
uniform vec2 hora;       // noite e poente, 0 a 1; x negativo = classica
uniform float comprime;  // onde a curva de brilho comeca; 1 = classica, sem curva

// VDC_BORDAS: bordas lisas (no lugar do GetEdge, que custava 18 leituras e esta desligado em ambient.frag)
#ifdef VDC_CHUVA
uniform vec3 olhaFrente, olhaLado, olhaCima;  // direcao de cada ponto da tela
#endif

layout(location = 0) out vec4 stdout;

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

// As mesmas contas de fimcidade.frag, aqui sobre a imagem ja iluminada
vec3 Raiz(vec2 p) { return sqrt(max(texture(map_accumulation, p).rgb, vec3(0.0))); }  // no olho, e nao na luz: senao o claro come o escuro
vec3 Lisa(vec2 p) {
  vec3 m = texture(map_accumulation, p).rgb;
#ifdef VDC_BORDAS
  vec2 e = vec2(1.0 / contextWidth, 1.0 / contextHeight);
  const vec3 k = vec3(0.52, 0.18, 0.50);  // vermelho e azul pesam mais: o gramado quase nao tem, entao o ruido dele nao conta como borda
  float a = dot(Raiz(p + vec2(-e.x, -e.y)), k), b = dot(Raiz(p + vec2(e.x, -e.y)), k), c = dot(Raiz(p + vec2(-e.x, e.y)), k), d = dot(Raiz(p + e), k), l = dot(sqrt(max(m, 0.0)), k);
  float alto = max(l, max(max(a, b), max(c, d))), baixo = min(l, min(min(a, b), min(c, d)));
  if (min(min(a, b), min(c, d)) < 0.02 || alto - baixo < max(0.05, alto * 0.16)) return m;
  vec2 dir = vec2(-((a + b) - (c + d)), (a + c) - (b + d));
  dir = clamp(dir / (min(abs(dir.x), abs(dir.y)) + max((a + b + c + d) * 0.02, 0.001)), -8.0, 8.0) * e;
  vec3 x = 0.5 * (Raiz(p - dir * 0.1667) + Raiz(p + dir * 0.1667));
  vec3 y = x * 0.5 + 0.25 * (Raiz(p - dir * 0.5) + Raiz(p + dir * 0.5));
  float ly = dot(y, k);
  y = ly < baixo || ly > alto ? x : y;
  m = y * y;
#endif
  return m;
}

// http://mouaif.wordpress.com/2009/01/05/photoshop-math-with-glsl-shaders/

#define GammaCorrection(color, gamma) pow(color, 1.0 / gamma)

// For all settings: 1.0 = 100% 0.5=50% 1.5 = 150%
vec3 ContrastSaturationBrightness(vec3 color, float brt, float con, float sat) {
  const vec3 LumCoeff = vec3(0.2125, 0.7154, 0.0721);
  // Increase or decrease these values to adjust r, g and b color channels seperately
  vec3 AvgLumin = vec3(0.5, 0.5, 0.5);
  vec3 brtColor = color * brt;
  vec3 intensity = vec3(dot(brtColor, LumCoeff));
  vec3 satColor = mix(intensity, brtColor, sat);
  vec3 conColor = mix(AvgLumin, satColor, con);

  return conColor;
}

vec3 AlternateContrast(vec3 color, float bias) {
  return color * (1.0 - bias) + (-cos(clamp(color, 0.0, 1.0) * 3.14159265) * 0.5 + 0.5) * bias;
}

// Curva suave contra o branco estourado: ate 'inicio' nada muda; acima dele o brilho sobe cada vez mais devagar e nunca chega a cortar
vec3 Compress(vec3 color, float inicio) {
  vec3 sobra = max(color - inicio, vec3(0.0));
  return min(color, vec3(inicio)) + (1.0 - inicio) * sobra / (sobra + (1.0 - inicio));
}


void main(void) {
  vec2 texCoord = gl_FragCoord.xy;
  texCoord.x -= contextX;
  texCoord.y -= contextY;
  texCoord.x /= contextWidth;
  texCoord.y /= contextHeight;

  vec3 base = Lisa(texCoord);

  vec4 modifier = texture(map_modifier, texCoord);

  // edge blur
  if (modifier.r > 0.0) {
    vec3 smoothPixel = vec3(0.0, 0.0, 0.0);
    smoothPixel += texture(map_accumulation, texCoord + vec2(0.0, 1.0 / contextHeight)).xyz;
    smoothPixel += texture(map_accumulation, texCoord + vec2(1.0 / contextWidth, 0.0)).xyz;
    smoothPixel += texture(map_accumulation, texCoord + vec2(0.0, -1.0 / contextHeight)).xyz;
    smoothPixel += texture(map_accumulation, texCoord + vec2(-1.0 / contextWidth, 0.0)).xyz;
    smoothPixel *= 0.25;
    base = base * (1.0 - modifier.r) + smoothPixel * modifier.r;
    //base = base * (1.0 - modifier.r) + vec3(0, 0, 0) * modifier.r * 0.5 + smoothPixel * modifier.r * 0.5; // cartooney effect
    //base = base * (1.0 - modifier.r) + vec3(0, 0, 0) * modifier.r * 0.8 + smoothPixel * modifier.r * 0.2; // cartooney effect
  }


  // SSAO blur

  // SSAO blur: optimized 4-tap filter with hardware bilinear sampling
  vec2 texelSize = 1.0 / vec2(contextWidth, contextHeight);
  float SSAO = (
    texture(map_modifier, texCoord + vec2(-0.75, -0.75) * texelSize).g +
    texture(map_modifier, texCoord + vec2( 0.75, -0.75) * texelSize).g +
    texture(map_modifier, texCoord + vec2(-0.75,  0.75) * texelSize).g +
    texture(map_modifier, texCoord + vec2( 0.75,  0.75) * texelSize).g
  ) * 0.25;
  //SSAO = clamp(SSAO * 3.0 - 2.0, 0.0, 1.0);

  //vec3 fragColor = vec3(SSAO);
  vec3 fragColor = base * SSAO;


  // fog

  float depth = texture(map_depth, texCoord).x;

  // convert from non-linear to linear
  float fragDepth = cameraClip.y / (depth - cameraClip.x);

//  vec3 fogColor = vec3(0.84, 0.98, 1.0);
//  vec3 fogColor = vec3(1.0, 0.9, 0.86);
//  vec3 fogColor = vec3(0.85, 0.65, 1.0);
  vec3 fogColor = hora.x < 0.0 ? vec3(0.85, 0.85, 0.9) : mix(mix(vec3(0.66, 0.74, 0.82), vec3(0.80, 0.58, 0.44), hora.y * 0.7), vec3(0.05, 0.06, 0.10), hora.x);

  if (chuva.x > 0.0 && hora.x >= 0.0) fogColor = mix(fogColor, mix(vec3(0.44, 0.48, 0.53), vec3(0.03, 0.035, 0.05), hora.x), min(chuva.x * 1.6, 0.94));
  float fogFactor = clamp(fragDepth * 0.01 * (1.0 - fogScale) - 0.16 * fogScale, 0.0, 0.25);

  fragColor = fragColor * (1.0 - fogFactor) + fogColor * fogFactor;
  if (depth > 0.999) fragColor = mix(fogColor, vec3(mix(0.62, 0.30, max(hora.x, 0.0))), clamp(base.g * 2.0, 0.0, 0.8)); // fill 'background'/sky

  float brightness = 1.0;
  float contrastBias = 0.3;//0.1; // 0 == normal .. 1 == 'fake hdri'
  float saturation = 0.95 * (0.4 + SSAO * 0.6); // SSAO shadows are less saturated



  if (comprime < 1.0) fragColor = Compress(fragColor, comprime);
  fragColor = ContrastSaturationBrightness(fragColor, brightness, 1.0, saturation);
  fragColor = AlternateContrast(fragColor, contrastBias);
  fragColor = clamp(fragColor, 0.0, 1.0);

  // Manual gamma correction for Android (emulating GL_FRAMEBUFFER_SRGB hardware conversion)
  fragColor = pow(fragColor, vec3(1.0 / 2.2));

#ifdef VDC_CHUVA
  fragColor = mix(fragColor, vec3(0.74, 0.79, 0.85) * chuvaClara, Chuva(normalize(olhaFrente + olhaLado * (texCoord.x * 2.0 - 1.0) + olhaCima * (texCoord.y * 2.0 - 1.0)), depth > 0.999 ? 999.0 : fragDepth) * 0.42);
#endif

  //gl_FragColor = vec4(fragColor, 0);
  //fragColor = vec3(0, 0.5, 1.0);
  stdout = vec4(fragColor, 0);
}
