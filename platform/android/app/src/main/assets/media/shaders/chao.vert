#version 300 es
precision highp float;

// Marcas no chao (sombra de contato, risco de carrinho) e pedacos de grama. Tudo num envio so por quadro
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;
in vec3 position;
in vec4 forma;         // canto (-1 a 1), tipo e forca
in vec3 tom;
out vec4 frag_forma;
out vec3 frag_tom;

void main(void) {
  frag_forma = forma;
  frag_tom = tom;
  gl_Position = projectionMatrix * viewMatrix * vec4(position, 1.0);
}
