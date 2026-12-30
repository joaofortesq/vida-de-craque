#version 300 es
precision highp float;

// Rede do gol. texcoord: malhas na largura e na altura; tangent.xy: quantas malhas tem o pano, para a corda da borda
uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;
in vec4 position;
in vec3 texcoord;
in vec3 tangent;
out vec2 frag_malha;
out vec2 frag_pano;

void main(void) {
  frag_malha = texcoord.st;
  frag_pano = tangent.xy;
  gl_Position = projectionMatrix * viewMatrix * modelMatrix * position;
}
