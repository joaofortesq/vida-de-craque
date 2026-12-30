#version 300 es
precision highp float;

uniform float solto;   // 0 marca que escurece o que ja esta pintado; 1 pedaco de grama ou de terra
in vec4 frag_forma;
in vec3 frag_tom;

layout(location = 0) out vec4 stdout0;
layout(location = 1) out vec4 stdout1;
layout(location = 2) out vec4 stdout2;

void main(void) {
  if (solto > 0.5) {
    stdout0 = vec4(frag_tom, 0.02);
    stdout1 = vec4(0.5, 0.5, 1.0, 0.1);
    stdout2 = vec4(0.0);
    return;
  }
  float k;
  if (frag_forma.z < 1.0) {                      // redonda; tipo = quanto a borda e dura, 0 a 1
    float r = length(frag_forma.xy);
    k = 1.0 - smoothstep(frag_forma.z * 0.85, 1.0, r);
  } else {                                       // risco: borda irregular
    float t = abs(frag_forma.y) + 0.22 * sin(frag_forma.x * 9.0 + frag_forma.w * 40.0) + 0.12 * sin(frag_forma.x * 23.0);
    k = (1.0 - smoothstep(0.45, 0.95, t)) * (1.0 - smoothstep(0.75, 1.0, abs(frag_forma.x)));
  }
  k *= frag_forma.w;
  if (k < 0.004) discard;
  stdout0 = vec4(mix(vec3(1.0), frag_tom, k), 1.0);
  stdout1 = vec4(1.0);
  stdout2 = vec4(1.0);
}
