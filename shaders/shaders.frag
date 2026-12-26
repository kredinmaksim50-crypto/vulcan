#version 450

layout(location = 0) in vec3 fragNormal;
layout(location = 1) in vec2 fragUV;
layout(location = 2) in vec3 fragColor;
layout(location = 3) in vec4 fragPosLightSpace;
layout(location = 4) in vec3 fragLightDir;
layout(location = 5) in vec3 fragWorldPos;
layout(location = 6) in vec3 fragCameraPos;

// Set 0: PBR-материал (5 биндингов)
layout(set = 0, binding = 0) uniform sampler2D albedoMap;
layout(set = 0, binding = 1) uniform sampler2D normalMap;
layout(set = 0, binding = 2) uniform sampler2D metallicRoughnessMap;
layout(set = 0, binding = 3) uniform sampler2D aoMap;

layout(set = 0, binding = 4) uniform PBRMaterialUBO {
    vec4 baseColorFactor;
    float metallicFactor;
    float roughnessFactor;
    float aoStrength;
} material;

// Set 1: Карта теней
layout(set = 1, binding = 0) uniform sampler2DShadow shadowMap;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

vec3 getNormalFromMap() {
    vec3 tangentNormal = texture(normalMap, fragUV).xyz * 2.0 - 1.0;
    vec3 N = normalize(fragNormal);

    // Если карта нормалей — это заглушка (0, 0, 1), не считаем сложный TBN
    if (length(tangentNormal.xy) < 0.02) {
        return N;
    }

    vec3 Q1  = dFdx(fragWorldPos);
    vec3 Q2  = dFdy(fragWorldPos);
    vec2 st1 = dFdx(fragUV);
    vec2 st2 = dFdy(fragUV);

    vec3 T_raw = Q1 * st2.t - Q2 * st1.t;
    if (length(T_raw) < 0.0001) {
        return N; // Защита от NaN
    }

    vec3 T = normalize(T_raw);
    // Правильная ортогонализация Грама-Шмидта, чтобы T и N были строго перпендикулярны
    T = normalize(T - dot(T, N) * N);
    vec3 B = cross(N, T);
    mat3 TBN = mat3(T, B, N);

    return normalize(TBN * tangentNormal);
}


float DistributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return a2 / max(denom, 0.0000001);
}

float GeometrySchlickGGX(float NdotV, float roughness) {
    float r = (roughness + 1.0);
    float k = (r * r) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k);
}

float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness) {
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    return GeometrySchlickGGX(NdotV, roughness) * GeometrySchlickGGX(NdotL, roughness);
}

vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float CalculateShadow(vec4 posLightSpace, vec3 normal, vec3 lightDir) {
    vec3 projCoords = posLightSpace.xyz / posLightSpace.w;
    vec2 uv = projCoords.xy * 0.5 + 0.5;
    float currentDepth = projCoords.z;

    if (currentDepth > 1.0) return 0.0;

    float bias = max(0.005 * (1.0 - dot(normal, lightDir)), 0.0005);
    return 1.0 - texture(shadowMap, vec3(uv, currentDepth - bias));
}

void main() {
    vec4 albedoSample = texture(albedoMap, fragUV);
    vec3 albedo = albedoSample.rgb * material.baseColorFactor.rgb * fragColor;

    // Стандарт glTF: G = Roughness, B = Metallic
    vec4 mrSample = texture(metallicRoughnessMap, fragUV);
    float roughness = clamp(mrSample.g * material.roughnessFactor, 0.04, 1.0);
    float metallic  = clamp(mrSample.b * material.metallicFactor, 0.0, 1.0);

    float ao = mix(1.0, texture(aoMap, fragUV).r, material.aoStrength);

    vec3 N = getNormalFromMap();
    vec3 V = normalize(fragCameraPos - fragWorldPos);
    vec3 L = normalize(fragLightDir);
    vec3 H = normalize(V + L);

    vec3 F0 = vec3(0.04);
    F0 = mix(F0, albedo, metallic);

    float NDF = DistributionGGX(N, H, roughness);
    float G   = GeometrySmith(N, V, L, roughness);
    vec3 F    = fresnelSchlick(max(dot(H, V), 0.0), F0);

    vec3 numerator    = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
    vec3 specular     = numerator / denominator;

    vec3 kS = F;
    vec3 kD = vec3(1.0) - kS;
    kD *= 1.0 - metallic;

    float NdotL = max(dot(N, L), 0.0);
    vec3 sunRadiance = vec3(2.5);

    vec3 Lo = (kD * albedo / PI + specular) * sunRadiance * NdotL;

    vec3 ambient = vec3(0.15) * albedo * ao;
    float shadow = CalculateShadow(fragPosLightSpace, N, L);

    vec3 color = ambient + (1.0 - shadow) * Lo;

    // Tone Mapping (Reinhard) + Gamma
    // (убери строку pow, если swapchain использует формат *_SRGB)
    color = color / (color + vec3(1.0));
    color = pow(color, vec3(1.0 / 2.2));

   outColor = vec4(color, albedoSample.a * material.baseColorFactor.a);




}
