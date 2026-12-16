#pragma once

namespace shaders {

inline constexpr const char* particle_vertex = R"GLSL(
#version 330 core
layout(location = 0) in vec3 aPosition;
layout(location = 1) in vec3 aColor;
uniform mat4 uView;
uniform mat4 uProjection;
uniform float uPointSize;
out vec3 vColor;
void main(){
    vec4 viewPosition = uView * vec4(aPosition, 1.0);
    gl_Position = uProjection * viewPosition;
    float perspective = 45.0 / max(-viewPosition.z, 1.0);
    gl_PointSize = clamp(uPointSize * perspective, 1.0, 14.0);
    vColor = aColor;
}
)GLSL";

inline constexpr const char* particle_fragment = R"GLSL(
#version 330 core
in vec3 vColor;
uniform float uOpacity;
uniform int uPointShape;
out vec4 fragColor;
void main(){
    if(uPointShape == 0){
        fragColor = vec4(vColor, uOpacity);
        return;
    }
    vec2 offset = gl_PointCoord - vec2(0.5);
    float distance = length(offset);
    if(distance > 0.5) discard;
    float falloff = 1.0 - smoothstep(0.1, 0.5, distance);
    fragColor = vec4(vColor, falloff * uOpacity);
}
)GLSL";

} 
