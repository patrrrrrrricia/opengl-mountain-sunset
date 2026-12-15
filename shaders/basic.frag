//--------------------------------------------------------FRAGMENT SHADER--------------------------------------------------------
//ruleaza pe GPU pentru fiecare fragment (pixel potential) al triunghiurilor rasterizate
//calculeaza culoarea finala (RGBA) combinand texturile/fallback-ul, luminile, umbrele, ceata si transparenta

#version 410 core   //versiune limbaj GLSL

//variabile de intrare primite din vertex shader (interpolate pe suprafata triunghiului)

in vec3 fPosition;         //pozitia locala primita din vertex shader
in vec3 fNormal;           //normala locala primita din vertex shader
in vec2 fTexCoords;        //coordonatele de textura UV (u, v) primite din vertex shader
in vec4 fPosLightSpace;    //pozitia fragmentului in spatiul luminii (pentru shadow mapping)

//variabila de iesire a fragment shader-ului (culoarea finala RGBA a pixelului)

out vec4 fColor;

//matrici uniform primite din C++ (prin glUniformMatrix4fv / glUniformMatrix3fv)

uniform mat4 model;           //transforma din spatiul local al obiectului in spatiul lumii (World Space)
uniform mat4 view;            //transforma din spatiul lumii in spatiul camerei (View / Eye Space)
uniform mat3 normalMatrix;    //transforma corect normalele in spatiul camerei (inverse transpose)

//-------------------------1. LUMINA DIRECTIONALA DE APUS(raze paralele, ca soarele)

uniform vec3 lightDir;        //directia luminii directionale
uniform vec3 lightColor;      //culoarea luminii de apus
uniform float lightIntensity; //intensitatea luminii de apus

//-------------------------SHADOW MAPPING (umbre proiectate din lumina directionala)
uniform sampler2D shadowMap;//harta de adancime randata din perspectiva luminii

//-------------------------2. LUMINA PUNCTIFORMA(felinare / sursa locala cu atenuare pe distanta)

// numar maxim de lumini punctiforme
#define MAX_POINT_LIGHTS 8

// numarul efectiv de lumini punctiforme active transmise din C++
uniform int numPointLights;

// pozitiile luminilor punctiforme (ex: felinare / surse locale)
uniform vec3 pointLightPositions[MAX_POINT_LIGHTS];
uniform vec3 pointLightColor;      //culoarea luminii punctiforme
uniform float pointLightIntensity; //intensitatea luminii punctiforme

//texturi, culoare de rezerva (fallback) si transparenta
uniform sampler2D diffuseTexture; //textura de culoare de baza (diffuse)
uniform sampler2D specularTexture;//textura pentru reflexii speculare
uniform bool useDiffuseTex;       //1 (true) daca foloseste textura diffuse, 0 (false) altfel
uniform bool useSpecularTex;      //1 (true) daca foloseste textura specular, 0 (false) altfel
uniform vec3 fallbackColor;       //culoarea folosita cand nu exista/nu se foloseste textura diffuse
uniform float alphaValue;         //gradul de opacitate/transparenta (1.0 = opac, < 1.0 = transparent)

//parametrii pentru ceata
uniform vec3 fogColor;        //culoarea cetii
uniform float fogDensity;     //densitatea cetii

//----------------------------------------------------PCF(factor de umplere)---pt ambient diffuse si specular------------------------------------------------
//calculeaza factorul de umbra (0.0 = complet luminat, 1.0 = in umbra) cu PCF 3x3
//PCF (filtrare prin comparare procentual) tehnica de netezire a marginilor umbrelor
//media rezultatelor binare(0 sau 1) din shadow map
float calculateShadow(vec4 fragPosLightSpace, vec3 normWorld, vec3 lightDirWorld)
{
    //trece din clip space in NDC ([-1, 1]) prin impartirea la w
    //NDC (coordonate normalizate de dispozitiv) este spatiul normalizat in intervalul [-1, 1] pe X, Y și Z, obtinut prin impartirea coordonatelor din Clip Space la w
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;

    //converteste coordonatele din [-1, 1] in [0, 1] pentru esantionarea texturii shadowMap
    projCoords = projCoords * 0.5f + 0.5f;

    //in afara cutiei luminii directionale nu aplicam umbra
    //fac inafara pt ca harta de adancime este doar pt zona cuprinsa in proiectia luminii
    //iese din functie si nu mai are date valide
    if (projCoords.z > 1.0f || projCoords.x < 0.0f || projCoords.x > 1.0f || projCoords.y < 0.0f || projCoords.y > 1.0f)
    {
        return 0.0f;
    }
    //adancimea curenta a fragmentului din perspectiva luminii
    float currentDepth = projCoords.z;

    //bias adaptiv in functie de unghiul normalei fata de lumina pentru a EVITA SHADOW ACNE
    //prod scalar dintre vectorul normal unitar si vectorul de directie a luminii directionale
    float bias = max(0.004f * (1.0f - dot(normWorld, normalize(lightDirWorld))), 0.0008f);

    //PCF 3x3: face media pe 9 esantioane din jurul pixelului pentru margini mai line
    float shadow = 0.0f;

    vec2 texelSize = 1.0f / vec2(textureSize(shadowMap, 0));
    for (int x = -1; x <= 1; ++x)
    {
        for (int y = -1; y <= 1; ++y)
        {
            // citeste adancimea salvata in shadow map pentru texelul vecin deplasat cu (x, y)
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;

            // verifica daca fragmentul curent (ajustat cu bias) este mai departe decat adancimea din shadow map
            if (currentDepth - bias > pcfDepth)
            {
                // fragmentul este in spatele obstacolului din perspectiva luminii -> adauga 1.0 (in umbra)
                shadow += 1.0f;
            }
            else
            {
                // fragmentul este vizibil pentru lumina -> adauga 0.0 (luminat)
                shadow += 0.0f;
            }
        }
    }
    shadow /= 9.0f;
    return shadow;
}

void main()
{
    //-------------------------------------------WORLD SPACE-------------------------------------------
    //calculeaza pozitia si normala fragmentului in spatiul lumii (world space)
    vec4 fPosWorld4 = model * vec4(fPosition, 1.0f);
    vec3 fPosWorld = fPosWorld4.xyz;
    vec3 normalWorld = normalize(mat3(model) * fNormal);

    //-------------------------------------------EYE SPACE-------------------------------------------
    //aduce pozitia fragmentului si normala in spatiul camerei (eye/view space) pentru calculele de iluminare
    vec4 fPosEye4 = view * fPosWorld4;
    vec3 fPosEye = fPosEye4.xyz;
    vec3 normalEye = normalize(normalMatrix * fNormal);

    //vectorul unitar de la fragment spre camera (in eye space camera este la originea (0, 0, 0))
    vec3 viewDir = normalize(-fPosEye);

    //----------------------------------------OBIECT TEXTURAT/NETEXTURAT------------------------
    //alege culoarea difuza de baza din textura sau fallbackColor
    vec3 texDiff;
    if (useDiffuseTex)
    {
        //extrage culoarea RGB din textura diffuse la coordonatele UV
        texDiff = texture(diffuseTexture, fTexCoords).rgb;
    }
    else
    {
        texDiff = fallbackColor; //cul de rez cand obiect nu are textura diffuse activa

        //cum compune lumina

        //ambient - zonele aflate in umbra
        //diffuse - creeaza volumul si suprafata obiectelor
        //specular - adauga reflexii luminoase

        //creste usor saturatia culorilor non-texturate pentru a evita aspectul sters/monoton
        //calculeaza luminanta (echivalentul in tonuri de gri) pe baza ponderilor perceptuale RGB
        float lum = dot(texDiff, vec3(0.299f, 0.587f, 0.114f));

        // creste usor saturatia (factor 1.25f > 1.0f fata de gri) si limiteaza RGB in [0.0f, 1.0f]
        texDiff = clamp(mix(vec3(lum), texDiff, 1.25f), 0.0f, 1.0f);
    }

    // alege valoarea speculara din textura sau o valoare implicita medie
    vec3 texSpec;
    if (useSpecularTex)
    {
        // extrage culoarea/intensitatea speculara din textura la coordonatele UV
        texSpec = texture(specularTexture, fTexCoords).rgb;
    }
    else
    {
        // foloseste o valoare implicita medie cand textura speculara nu este activa
        texSpec = vec3(0.45f);
    }

    //-------------------------1. LUMINA DIRECTIONALA (apus / tonuri reci echilibrate) -> in eyespace, ambient, diffuse si specular
    //transforma directia luminii in eye space (w = 0.0f deoarece este vector de directie)
    vec3 dirLightN = normalize(vec3(view * vec4(lightDir, 0.0f)));

    //componenta ambientala usor rece pentru a pastra albul curat in zonele de umbra
    float ambientStrength = 0.40f;
    vec3 coolAmbientTint = mix(lightColor, vec3(0.82f, 0.88f, 1.0f), 0.55f);
    vec3 ambient = ambientStrength * coolAmbientTint * lightIntensity;

    //componenta difuza proportionala cu unghiul dintre normala si directia luminii
    float diffCoeff = max(dot(normalEye, dirLightN), 0.0f);
    vec3 diffuse = diffCoeff * lightColor * lightIntensity;

    //componenta speculara (reflexia concentrata spre camera)
    // directia razei reflectate fata de normala (-dirLightN indica spre sursa de lumina)
    vec3 reflectDir = reflect(-dirLightN, normalEye);
    float specCoeff = pow(max(dot(viewDir, reflectDir), 0.0f), 32.0f);         //exp 32 -> pata de luciu
    vec3 specular = 0.45f * specCoeff * lightColor * lightIntensity * texSpec;   // 0.45f  pondere speculara

    //calculeaza umbra proiectata pe suprafetele opace din harta de adancime
    float shadow = (alphaValue > 0.99f) ? calculateShadow(fPosLightSpace, normalWorld, lightDir) : 0.0f;

    //combina componentele luminii directionale peste culoarea de baza (umbrele atenueaza difuza si speculara)
    vec3 litColor = ambient * texDiff + (1.0f - shadow) * (diffuse * texDiff + specular);

    //-------------------------2. LUMINA PUNCTIFORMA (felinare / sursa locala)  -distanta dintre fragmnet curent si poz luminii punctiforme
    // acumulator pentru contributia totala a tuturor luminilor punctiforme active
    vec3 totalPointLight = vec3(0.0f);
    int activeLights = clamp(numPointLights, 0, MAX_POINT_LIGHTS);

    //fiec sursa locala si activa
    for (int i = 0; i < activeLights; ++i)
    {
        //aduce pozitia luminii punctiforme in eye space (w = 1.0f deoarece este un punct)
        vec3 pointPosEye = vec3(view * model * vec4(pointLightPositions[i], 1.0f));

        //vectorul de la fragment spre lumina punctiforma si distanta reala
        vec3 toPoint = pointPosEye - fPosEye;
        float dist = length(toPoint);
        vec3 pointDirN = normalize(toPoint);

        //atenuarea luminii odata cu distanta (constant + liniar + patratic)
        float attenuation = 1.0f / (1.0f + 0.09f * dist + 0.032f * dist * dist);

        //difuza si speculara pentru lumina punctiforma
        float pDiff = max(dot(normalEye, pointDirN), 0.0f);
        vec3 pReflect = reflect(-pointDirN, normalEye);
        float pSpec = pow(max(dot(viewDir, pReflect), 0.0f), 24.0f);

        //adauga contributia sursei curente
        totalPointLight += ((pDiff * texDiff) + 0.40f * pSpec * texSpec) * pointLightColor * pointLightIntensity * attenuation;
    }

    if (alphaValue > 0.99f)
    {
        float warmMask = clamp((texDiff.r - texDiff.b) * 2.2f, 0.0f, 1.0f) * smoothstep(0.35f, 0.85f, texDiff.r);
        totalPointLight += texDiff * pointLightColor * (0.45f * pointLightIntensity) * warmMask;
    }

    //adauga contributia luminii punctiforme peste culoarea deja iluminata
    litColor += totalPointLight; 

    //-------------------------3. CEATA IN FUNCTIE DE DISTANTA FATA DE CAMERA
    //distanta de la camera (originea in eye space) pana la fragment
    float camDist = length(fPosEye);

    //factorul de ceata exponential-patratic limitat in [0.0, 1.0]
   //calc factorul de ceata (0.0 = fara ceata, 1.0 = ceata maxima) exponential-patratic dupa distanta si densitate
    float fogFactor = clamp(1.0f - exp(-pow(camDist * fogDensity, 2.0f)), 0.0f, 1.0f);

    //combina culoarea iluminata (limitata la 1.0f) cu culoarea cetii pe baza fogFactor
   // face mix intre culoarea iluminata si fogColor, controlat de factorul de ceata fogFactor (0 = doar lumina, 1 = doar ceata)
    vec3 finalColor = mix(min(litColor, 1.0f), fogColor, fogFactor);

    //scrie culoarea finala RGBA si gradul de transparenta alphaValue
    fColor = vec4(finalColor, alphaValue);
}
