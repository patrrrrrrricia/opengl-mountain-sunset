#version 410 core

in vec3 fPosition;
in vec3 fNormal;
in vec2 fTexCoords;

out vec4 fColor;

uniform mat4 model;
uniform mat4 view;
uniform mat3 normalMatrix;

// sursa 1: lumina directionala de apus
uniform vec3 lightDir;
uniform vec3 lightColor;
uniform float lightIntensity;

// sursa 2: lumina punctiforma (felinare)
uniform vec3 pointLightPos;
uniform vec3 pointLightColor;
uniform float pointLightIntensity;

// texturi, fallback culoare si transparenta
uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform bool useDiffuseTex;
uniform bool useSpecularTex;
uniform vec3 fallbackColor;
uniform float alphaValue;

// ceata
uniform vec3 fogColor;
uniform float fogDensity;

void main()
{
    // coordonate in eye space
    vec4 fPosEye4 = view * model * vec4(fPosition, 1.0f);
    vec3 fPosEye = fPosEye4.xyz;
    vec3 normalEye = normalize(normalMatrix * fNormal);
    vec3 viewDir = normalize(-fPosEye);

    // culoare de baza din textura sau din fallback (evita siluetele complet negre)
    vec3 texDiff = useDiffuseTex ? texture(diffuseTexture, fTexCoords).rgb : fallbackColor;
    vec3 texSpec = useSpecularTex ? texture(specularTexture, fTexCoords).rgb : vec3(0.5f);

    // 1. lumina directionala (apus)
    vec3 dirLightN = normalize(vec3(view * vec4(lightDir, 0.0f)));
    float ambientStrength = 0.25f;
    vec3 ambient = ambientStrength * lightColor * lightIntensity;

    float diffCoeff = max(dot(normalEye, dirLightN), 0.0f);
    vec3 diffuse = diffCoeff * lightColor * lightIntensity;

    vec3 reflectDir = reflect(-dirLightN, normalEye);
    float specCoeff = pow(max(dot(viewDir, reflectDir), 0.0f), 32.0f);
    vec3 specular = 0.45f * specCoeff * lightColor * lightIntensity * texSpec;

    vec3 litColor = (ambient + diffuse) * texDiff + specular;

    // 2. lumina punctiforma (felinare in spatiul scenei/eye)
    vec3 pointPosEye = vec3(view * model * vec4(pointLightPos, 1.0f));
    vec3 toPoint = pointPosEye - fPosEye;
    float dist = length(toPoint);
    vec3 pointDirN = normalize(toPoint);
    float attenuation = 1.0f / (1.0f + 0.09f * dist + 0.032f * dist * dist);

    float pDiff = max(dot(normalEye, pointDirN), 0.0f);
    vec3 pReflect = reflect(-pointDirN, normalEye);
    float pSpec = pow(max(dot(viewDir, pReflect), 0.0f), 24.0f);
    litColor += ((pDiff * texDiff) + 0.35f * pSpec * texSpec) * pointLightColor * pointLightIntensity * attenuation;

    // 3. ceata in functie de distanta fata de camera
    float camDist = length(fPosEye);
    float fogFactor = clamp(1.0f - exp(-pow(camDist * fogDensity, 2.0f)), 0.0f, 1.0f);
    vec3 finalColor = mix(min(litColor, 1.0f), fogColor, fogFactor);

    fColor = vec4(finalColor, alphaValue);
}