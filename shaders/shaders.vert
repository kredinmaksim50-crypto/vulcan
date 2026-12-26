#version 450

layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec3 inColor;

layout(push_constant) uniform PushConstants {
    mat4 viewProj;
    mat4 model;
} push;

// Данные солнца и камеры (DescriptorSet 1, binding 1)
layout(set = 1, binding = 1) uniform ShadowData {
    mat4 lightSpaceMatrix;
    vec4 lightDir;  // Направление ОТ поверхности К солнцу (xyz)
    vec4 cameraPos; // Позиция камеры в мире (xyz) <-- ДОБАВИТЬ В C++ СТРУКТУРУ!
} shadowData;

layout(location = 0) out vec3 fragNormal;
layout(location = 1) out vec2 fragUV;
layout(location = 2) out vec3 fragColor;
layout(location = 3) out vec4 fragPosLightSpace;
layout(location = 4) out vec3 fragLightDir;
layout(location = 5) out vec3 fragWorldPos;
layout(location = 6) out vec3 fragCameraPos;

void main() {
    vec4 worldPos = push.model * vec4(inPosition, 1.0);
    gl_Position = push.viewProj * worldPos;
    
    fragNormal = mat3(transpose(inverse(push.model))) * inNormal;
    fragUV = inUV;
    fragColor = inColor;
    
    fragPosLightSpace = shadowData.lightSpaceMatrix * worldPos;
    fragLightDir = shadowData.lightDir.xyz;
    fragWorldPos = worldPos.xyz;
    fragCameraPos = shadowData.cameraPos.xyz;
}
