#version 450

layout(location = 0) in vec3 fragNormal;
layout(location = 1) in vec2 fragUV;
layout(location = 2) in vec3 fragColor;
layout(location = 5) in vec3 fragWorldPos;

layout(set = 0, binding = 0) uniform sampler2D albedoMap;
layout(set = 0, binding = 1) uniform sampler2D normalMap;
layout(set = 0, binding = 2) uniform sampler2D metallicRoughnessMap;
layout(set = 0, binding = 3) uniform sampler2D aoMap;
layout(set = 0, binding = 4) uniform PBRMaterialUBO {
    vec4  baseColorFactor;
    float metallicFactor;
    float roughnessFactor;
    float aoStrength;
} material;

layout(set = 1, binding = 0) uniform sampler2DArrayShadow shadowMap;
layout(set = 1, binding = 1) uniform ShadowUBO {
    vec4 cascadeSplits;
    vec4 cascadeRadii;
    mat4 cascadeMatrices[3];
    mat4 cameraView;
    vec4 lightDir;
    vec4 cameraPos;
} shadowData;
layout(set = 1, binding = 2) uniform sampler2DArray shadowMapRaw;

layout(location = 0) out vec4 outColor;

const float PI = 3.14159265359;

// Единый 16-точечный диск Пуассона (хватает и для поиска блокеров, и для мягкой тени с вращением)
const vec2 poissonDisk[16] = vec2[](
    vec2(-0.942016, -0.399062), vec2( 0.945586, -0.768907),
    vec2(-0.094184, -0.929389), vec2( 0.344959,  0.293878),
    vec2(-0.915886,  0.457714), vec2(-0.815442, -0.879125),
    vec2(-0.382775,  0.276768), vec2( 0.974844,  0.756484),
    vec2( 0.443233, -0.975116), vec2( 0.537430, -0.473734),
    vec2(-0.264969, -0.418930), vec2( 0.791975,  0.190902),
    vec2(-0.241888,  0.997065), vec2(-0.814100,  0.914376),
    vec2( 0.199841,  0.786414), vec2( 0.143832, -0.141008)
);

// --- Нормали с защитой от NaN ---

vec3 GetNormal(vec3 N, vec3 dpdx, vec3 dpdy, vec2 duvdx, vec2 duvdy) {
    vec3 mapN = texture(normalMap, fragUV).xyz * 2.0 - 1.0;
    if (dot(mapN.xy, mapN.xy) < 0.0004) return N;

    vec3 T = dpdx * duvdy.t - dpdy * duvdx.t;
    T -= dot(T, N) * N; // Сразу вычитаем проекцию на N (ортогонализация)

    // Если касательный вектор выродился у края экрана — возвращаем обычную нормаль без NaN
    if (dot(T, T) < 1e-8) return N;

    T = normalize(T);
    vec3 B = cross(N, T);
    return normalize(mat3(T, B, N) * mapN);
}

// --- PBR (Cook-Torrance) ---

vec3 CalcPBR(vec3 N, vec3 V, vec3 L, vec3 albedo, float metallic, float roughness) {
    vec3 H = normalize(V + L);
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.001);
    float NdotH = max(dot(N, H), 0.0);

    // GGX Normal Distribution
    float a  = roughness * roughness;
    float a2 = a * a;
    float d  = NdotH * NdotH * (a2 - 1.0) + 1.0;
    float D  = a2 / max(PI * d * d, 1e-7);

    // Smith Geometry
    float k = (roughness + 1.0) * (roughness + 1.0) * 0.125;
    float G = (NdotV / (NdotV * (1.0 - k) + k)) * (NdotL / (NdotL * (1.0 - k) + k));

    // Schlick Fresnel
    vec3 F0 = mix(vec3(0.04), albedo, metallic);
    vec3 F  = F0 + (1.0 - F0) * pow(1.0 - max(dot(H, V), 0.0), 5.0);

    vec3 specular = (D * G * F) / (4.0 * NdotV * NdotL + 0.0001);
    vec3 kD = (1.0 - F) * (1.0 - metallic);

    return (kD * albedo / PI + specular) * vec3(2.5) * NdotL;
}

// --- Тени: CSM + PCSS ---

float SampleCascade(int idx, vec3 worldPos, vec3 N, vec3 L, mat2 rot) {
    float texSize     = float(textureSize(shadowMap, 0).x);
    float texelMeters = (shadowData.cascadeRadii[idx] * 2.0) / max(texSize, 1.0);
    float depthExtent = max(shadowData.cascadeRadii[idx] * 20.0, 300.0);

    // Смещение по нормали от теневого акне
    float cosTheta = clamp(dot(N, L), 0.0, 1.0);
    float sinTheta = sqrt(max(0.0, 1.0 - cosTheta * cosTheta));
    vec3 biasedPos = worldPos + N * texelMeters * (0.65 + 1.85 * sinTheta);

    vec4 proj = shadowData.cascadeMatrices[idx] * vec4(biasedPos, 1.0);
    vec2 uv   = proj.xy * 0.5 + 0.5;
    float z   = proj.z;

    if (z <= 0.0 || z >= 1.0 || any(lessThanEqual(uv, vec2(0.0))) || any(greaterThanEqual(uv, vec2(1.0)))) {
        return 0.0;
    }

    float bias = max(texelMeters * 1.5 * (sinTheta / max(cosTheta, 0.15)) / depthExtent, 1e-6);

    // 1. Поиск блокеров
    float searchUV = clamp(0.525 / max(texelMeters, 1e-4), 2.0, 48.0) / texSize;
    float blockerSum = 0.0;
    int blockers = 0;

    for (int i = 0; i < 16; ++i) {
        vec2 sampleUV = clamp(uv + (rot * poissonDisk[i]) * searchUV, vec2(0.0005), vec2(0.9995));
        float mapZ = texture(shadowMapRaw, vec3(sampleUV, float(idx))).r;
        if (mapZ < z - bias) {
            blockerSum += mapZ;
            blockers++;
        }
    }

    if (blockers == 0) return 0.0;

    // 2. Размер полутени в метрах -> в UV (без скачков на стыках каскадов)
    float distMeters  = max((z - blockerSum / float(blockers)) * depthExtent, 0.0);
    float penumbraM   = clamp(distMeters * 0.010, 0.0, 0.35);
    float filterUV    = clamp(penumbraM / max(texelMeters, 1e-4), 1.0, 48.0) / texSize;

    // 3. Мягкая фильтрация PCF (16 выборок с вращением шумом)
    float shadow = 0.0;
    for (int i = 0; i < 16; ++i) {
        vec2 sampleUV = clamp(uv + (rot * poissonDisk[i]) * filterUV, vec2(0.0005), vec2(0.9995));
        shadow += 1.0 - texture(shadowMap, vec4(sampleUV, float(idx), z - bias));
    }

    return shadow / 16.0;
}

float CalcShadow(vec3 worldPos, vec3 N, vec3 L) {
    if (dot(N, L) <= 0.0) return 1.0;

    float depth = abs((shadowData.cameraView * vec4(worldPos, 1.0)).z);
    if (depth >= shadowData.cascadeSplits.z) return 0.0;

    // Выбор каскада (0, 1 или 2)
    int idx = int(depth > shadowData.cascadeSplits.x) + int(depth > shadowData.cascadeSplits.y);

    // Случайный поворот диска для каждого пикселя (убирает лесенки при 16 выборках)
    float angle = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715)))) * 6.2831853;
    float s = sin(angle), c = cos(angle);
    mat2 rot = mat2(c, -s, s, c);

    float shadow = SampleCascade(idx, worldPos, N, L, rot);

    // Плавный переход на последних 12% каскада
    float start = (idx == 0) ? 0.0 : ((idx == 1) ? shadowData.cascadeSplits.x : shadowData.cascadeSplits.y);
    float end   = (idx == 0) ? shadowData.cascadeSplits.x : ((idx == 1) ? shadowData.cascadeSplits.y : shadowData.cascadeSplits.z);
    float blendStart = end - (end - start) * 0.12;

    if (depth > blendStart) {
        float t = smoothstep(blendStart, end, depth);
        float nextShadow = (idx < 2) ? SampleCascade(idx + 1, worldPos, N, L, rot) : 0.0;
        shadow = mix(shadow, nextShadow, t);
    }

    return shadow;
}

// --- Main ---

void main() {
    vec3 dpdx = dFdx(fragWorldPos);
    vec3 dpdy = dFdy(fragWorldPos);
    vec2 duvdx = dFdx(fragUV);
    vec2 duvdy = dFdy(fragUV);

    vec4 albedoTex = texture(albedoMap, fragUV);
    float alpha = albedoTex.a * material.baseColorFactor.a;
    if (alpha < 0.5) discard;

    vec3 albedo    = albedoTex.rgb * material.baseColorFactor.rgb * fragColor;
    vec4 mr        = texture(metallicRoughnessMap, fragUV);
    float rough    = clamp(mr.g * material.roughnessFactor, 0.04, 1.0);
    float metallic = clamp(mr.b * material.metallicFactor, 0.0, 1.0);
    float ao       = mix(1.0, texture(aoMap, fragUV).r, material.aoStrength);

    vec3 geomN = normalize(fragNormal);
    vec3 N     = GetNormal(geomN, dpdx, dpdy, duvdx, duvdy);
    vec3 V     = normalize(shadowData.cameraPos.xyz - fragWorldPos);
    vec3 L     = normalize(shadowData.lightDir.xyz);

    // Прямой свет + полусферический Ambient
    vec3 direct  = CalcPBR(N, V, L, albedo, metallic, rough);
    vec3 hemi    = mix(vec3(0.14, 0.12, 0.10), vec3(0.22, 0.28, 0.38), N.y * 0.5 + 0.5);
    vec3 ambient = (hemi + max(dot(N, -L), 0.0) * 0.06) * albedo * ao;

    float shadow = CalcShadow(fragWorldPos, geomN, L);
    vec3 color   = ambient + (1.0 - shadow) * direct;

    // Защита от NaN + Tone Mapping + Gamma
    if (any(isnan(color))) color = ambient;
    color = color / (color + 1.0);
    color = pow(color, vec3(1.0 / 2.2));

    outColor = vec4(color, alpha);
}
