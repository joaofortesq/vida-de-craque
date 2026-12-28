#version 300 es
precision highp float;

// Ruas e casas da cidade. A cor da parede vem no lugar da tangente; aspereza e brilho no lugar da bitangente.
uniform mat4 modelMatrix;
uniform mat4 viewMatrix;
uniform mat4 projectionMatrix;

in vec4 position;
in vec3 normal;
in vec3 texcoord;
in vec3 tangent;
in vec3 bitangent;

out vec3 frag_mundo;
out vec3 frag_normal;
out vec2 frag_texcoord;
out vec3 frag_cor;
out vec3 frag_extra;

void main(void) {
  vec4 p = modelMatrix * vec4(position.xyz, 1.0);
  frag_mundo = p.xyz;
  frag_normal = normal;
  frag_texcoord = texcoord.xy;
  frag_cor = tangent;
  frag_extra = bitangent;
  gl_Position = projectionMatrix * viewMatrix * p;
}
