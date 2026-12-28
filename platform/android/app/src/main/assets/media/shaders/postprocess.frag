#version 300 es
precision highp float;

#pragma optimize(on)

uniform sampler2D map_accumulation; // 0
uniform sampler2D map_modifier;     // 1
uniform sampler2D map_depth;        // 2

uniform float contextWidth;
uniform float contextHeight;
uniform float contextX;
uniform float contextY;

uniform vec2 cameraClip;

uniform float fogScale;

// Ceu da cidade: direcao do olhar em cada ponto da tela
uniform float ceuLigado;
uniform vec3 ceuFrente;
uniform vec3 ceuLado;
uniform vec3 ceuCima;
uniform vec3 ceuSol;

float ru(vec2 p) { return fract(sin(dot(p, vec2(41.3, 289.1))) * 4375.85); }
float rv(vec2 p) { vec2 i = floor(p), f = fract(p); f = f * f * (3.0 - 2.0 * f); return mix(mix(ru(i), ru(i + vec2(1, 0)), f.x), mix(ru(i + vec2(0, 1)), ru(i + vec2(1, 1)), f.x), f.y); }
vec3 Ceu(vec3 d) {
  float h = max(d.z, 0.0);
  vec3 c = mix(vec3(0.60, 0.72, 0.84), vec3(0.13, 0.32, 0.68), pow(h, 0.55));
  float s = max(dot(d, ceuSol), 0.0);
  c += vec3(1.0, 0.8, 0.5) * (pow(s, 900.0) * 3.0 + pow(s, 12.0) * 0.16);
  if (d.z > 0.03) {
    vec2 p = d.xy / (d.z + 0.12) * 1.3;
    float n = rv(p) * 0.5 + rv(p * 2.1 + 3.0) * 0.27 + rv(p * 4.3 + 7.0) * 0.15 + rv(p * 8.9) * 0.08;
    c = mix(c, vec3(0.92, 0.93, 0.95), smoothstep(0.50, 0.78, n) * smoothstep(0.03, 0.2, d.z) * 0.85);
  }
  return c;
}

layout(location = 0) out vec4 stdout;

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

vec3 Compress(vec3 color, float startThreshold, float endThreshold) {
  float range = endThreshold - startThreshold;
  float compressedRange = 1.0 - startThreshold;
  for (int c = 0; c < 3; c++) {
    if (color[c] > startThreshold) {
      color[c] = (color[c] - startThreshold) / range; // 0 to 1
      color[c] = pow(color[c], 0.5);
      color[c] = startThreshold + color[c] * compressedRange;
    }
  }
  return color;
}


void main(void) {
  vec2 texCoord = gl_FragCoord.xy;
  texCoord.x -= contextX;
  texCoord.y -= contextY;
  texCoord.x /= contextWidth;
  texCoord.y /= contextHeight;

  vec4 accum = texture(map_accumulation, texCoord);
  vec3 base = accum.rgb;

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
  vec3 fogColor = vec3(0.85, 0.85, 0.9);

  float fogFactor = clamp(fragDepth * 0.01 * (1.0 - fogScale) - 0.16 * fogScale, 0.0, 0.25);

  fragColor = fragColor * (1.0 - fogFactor) + fogColor * fogFactor;
  if (ceuLigado > 0.5) {
    if (depth > 0.99999) fragColor = Ceu(normalize(ceuFrente + ceuLado * (texCoord.x * 2.0 - 1.0) + ceuCima * (texCoord.y * 2.0 - 1.0)));
    else fragColor = mix(base * SSAO, vec3(0.60, 0.70, 0.80), clamp((fragDepth - 25.0) / 260.0, 0.0, 0.55));
  } else if (depth > 0.999) fragColor = fogColor; // fill 'background'/sky

  float brightness = 1.0;
  float contrastBias = 0.3;//0.1; // 0 == normal .. 1 == 'fake hdri'
  float saturation = 0.95 * (0.4 + SSAO * 0.6); // SSAO shadows are less saturated



  fragColor = ContrastSaturationBrightness(fragColor, brightness, 1.0, saturation);
  fragColor = AlternateContrast(fragColor, contrastBias);
  fragColor = clamp(fragColor, 0.0, 1.0);

  // Manual gamma correction for Android (emulating GL_FRAMEBUFFER_SRGB hardware conversion)
  fragColor = pow(fragColor, vec3(1.0 / 2.2));

  //gl_FragColor = vec4(fragColor, 0);
  //fragColor = vec3(0, 0.5, 1.0);
  stdout = vec4(fragColor, 0);
}
