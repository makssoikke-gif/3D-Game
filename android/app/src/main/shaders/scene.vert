#version 450
layout(push_constant) uniform PushConstants { mat4 mvp; vec4 tint; } pc;
layout(location=0) out vec3 vColor;
const vec3 cube[36] = vec3[](
 vec3(-.5,-.5,.5),vec3(.5,-.5,.5),vec3(.5,.5,.5), vec3(-.5,-.5,.5),vec3(.5,.5,.5),vec3(-.5,.5,.5),
 vec3(.5,-.5,-.5),vec3(-.5,-.5,-.5),vec3(-.5,.5,-.5), vec3(.5,-.5,-.5),vec3(-.5,.5,-.5),vec3(.5,.5,-.5),
 vec3(-.5,-.5,-.5),vec3(-.5,-.5,.5),vec3(-.5,.5,.5), vec3(-.5,-.5,-.5),vec3(-.5,.5,.5),vec3(-.5,.5,-.5),
 vec3(.5,-.5,.5),vec3(.5,-.5,-.5),vec3(.5,.5,-.5), vec3(.5,-.5,.5),vec3(.5,.5,-.5),vec3(.5,.5,.5),
 vec3(-.5,.5,.5),vec3(.5,.5,.5),vec3(.5,.5,-.5), vec3(-.5,.5,.5),vec3(.5,.5,-.5),vec3(-.5,.5,-.5),
 vec3(-.5,-.5,-.5),vec3(.5,-.5,-.5),vec3(.5,-.5,.5), vec3(-.5,-.5,-.5),vec3(.5,-.5,.5),vec3(-.5,-.5,.5)
);
void main() {
 vec3 p;
 if (gl_VertexIndex < 36) {
   p = cube[gl_VertexIndex];
   vec3 face = abs(normalize(p));
   vColor = pc.tint.rgb * (0.72 + dot(face, vec3(0.12,0.18,0.10)));
 } else {
   const vec3 ground[6] = vec3[](
    vec3(-4.0,-0.65,-4.0),vec3(4.0,-0.65,4.0),vec3(4.0,-0.65,-4.0),
    vec3(-4.0,-0.65,-4.0),vec3(-4.0,-0.65,4.0),vec3(4.0,-0.65,4.0)
   );
   p = ground[gl_VertexIndex-36];
   vColor = pc.tint.rgb;
 }
 gl_Position = pc.mvp * vec4(p,1.0);
}
