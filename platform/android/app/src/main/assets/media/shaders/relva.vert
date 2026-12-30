#version 300 es
precision highp float;

// Gramado novo: so passa a posicao no campo; todo o acabamento sai em relva.frag
uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;
in vec4 position;
in vec3 texcoord;
out vec3 frag_mundo;
out vec2 frag_texcoord;

void main(void) {
  vec4 p = modelMatrix * position;
  frag_mundo = p.xyz;
  frag_texcoord = texcoord.st;
  gl_Position = projectionMatrix * viewMatrix * p;
}
