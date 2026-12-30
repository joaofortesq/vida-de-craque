#version 300 es
precision highp float;

#pragma optimize(on)

uniform sampler2D map_albedo;
uniform sampler2D map_normal;
uniform sampler2D map_specular;
uniform sampler2D map_illumination;

uniform vec3 materialparams;
uniform vec3 materialbools;
uniform vec3 tintaPele;   // atleta: a textura guarda o tom relativo, e a cor vem daqui
uniform vec3 tintaCabelo;

// all these are in eye-space
in vec4 frag_position;
in vec3 frag_normal;
in vec3 frag_texcoord;
in vec3 frag_tangent;
in vec3 frag_bitangent;

layout(location = 0) out vec4 stdout0;
layout(location = 1) out vec4 stdout1;
layout(location = 2) out vec4 stdout2;

void main(void) {

  vec4 base = texture(map_albedo, frag_texcoord.st);
  if (materialparams.z < -4.5) {        // rosto do seu atleta, ja pintado pela carreira
    if (base.a < 0.5) discard;
    base.rgb *= base.rgb * 0.78;
  } else if (materialparams.z < -3.5) { // nome e numero
    if (base.a < 0.4) discard;
    base.rgb = tintaPele;
  } else if (materialparams.z < -2.0) { // atleta: alfa 1 roupa, 0.8 pele, 0.6 cabelo
    if (base.a < 0.3) discard;
    vec3 tom = mix(tintaCabelo, tintaPele, clamp(base.a * 5.0 - 3.0, 0.0, 1.0)) * 2.03; // 2.6 da textura x 0.78 da luz do campo
    base.rgb *= base.rgb * mix(tom, vec3(1.0), clamp(base.a * 5.0 - 4.0, 0.0, 1.0));
  } else {
  if (base.a < 0.5) discard;
  if (materialparams.z < 0.0) base.rgb *= base.rgb; // pessoa da cidade: textura guardada como raiz da cor
  }
  vec3 bump;
  if (materialbools.x == 1.0) {
    bump = normalize(texture(map_normal, frag_texcoord.st).xyz * 2.0 - 1.0);
  } else {
    bump = vec3(0.0, 0.0, 1.0);
  }
  float spec;
  if (materialbools.y == 1.0) {
    spec = texture(map_specular, frag_texcoord.st).x * materialparams.y;
  } else {
    spec = materialparams.y;
  }
  float illumination;
  if (materialbools.z == 1.0) {
    illumination = texture(map_illumination, frag_texcoord.st).x;
  } else {
    illumination = max(materialparams.z, 0.0);
  }


  // todo: make sure bump mapping is 'correct'; more info @ http://blog.selfshadow.com/publications/blending-in-detail/

  // recently disabled vec3 n = normalize(frag_normal);
  vec3 bumpNormal = bump.x * frag_tangent + bump.y * frag_bitangent + bump.z * frag_normal;//n;

  // partial derivative
  // bumpNormal = normalize(vec3(n.xy * bn.z + bn.xy * n.z, n.z * bn.z));

  // white-out blending
  //bumpNormal = normalize(vec3(n.xy + bn.xy, n.z * bn.z));

  //bn = bn.x * frag_tangent + bn.y * frag_bitangent + bn.z * vec3(0, 0, 1);

  bumpNormal = normalize(bumpNormal);

  stdout0 = vec4(base.rgb, spec);
  // Encode normals from [-1,1] to [0,1] range for RGBA8 framebuffer compatibility
  // (gl4es downgrades RGBA16F to RGBA8 which clamps negative values)
  stdout1 = vec4(bumpNormal.xyz * 0.5 + 0.5, min(materialparams.x, 0.97)); // 1 fica para as lampadas dos cenarios
  //gl_FragData[2] = vec4(frag_position.xyz, illumination); // *fixed* position data is needed for the ssao ambient shader. maybe a bit inefficient? in the other shaders, position is calculated on the fly
  stdout2 = vec4(0.0, 0.0, 0.0, illumination); // free channels! for future use, methinks :)
}
