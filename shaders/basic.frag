//--------------------------------------------------------FRAGMENT SHADER--------------------------------------------------------
//ruleaza pe GPU pentru fiecare fragment (pixel potential) al triunghiurilor rasterizate
//calculeaza culoarea finala (RGBA) combinand texturile/fallback-ul, luminile, ceata si transparenta

#version 410 core   //versiune limbaj GLSL

//variabile de intrare primite din vertex shader (interpolate pe suprafata triunghiului)
in vec3 fPosition;         //pozitia primita din vertex shader
in vec3 fNormal;           //normala primita din vertex shader
in vec2 fTexCoords;        //coordonatele de textura UV (u, v) primite din vertex shader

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

//-------------------------2. LUMINA PUNCTIFORMA(felinare / sursa locala cu atenuare pe distanta)
uniform vec3 pointLightPos;        //pozitia luminii punctiforme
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

void main()
{
    //aduce pozitia fragmentului si normala in spatiul camerei (eye/view space) pentru calculele de iluminare
    vec4 fPosEye4 = view * model * vec4(fPosition, 1.0f);
    vec3 fPosEye = fPosEye4.xyz;
    vec3 normalEye = normalize(normalMatrix * fNormal);

    //vectorul de la fragment spre camera (in eye space camera se afla in origine (0,0,0), deci -fPosEye)
    vec3 viewDir = normalize(-fPosEye);

    //alege culoarea diffuse din textura sau din fallbackColor (evita siluetele complet negre cand nu este textura)
    vec3 texDiff;

    if (useDiffuseTex)
    {
        //extrage RGB din textura diffuse la coordonatele UV
        texDiff = texture(diffuseTexture, fTexCoords).rgb;
    }
    else
    {
        //foloseste culoarea de rezerva cand obiectul nu are textura diffuse activa
        texDiff = fallbackColor;
    }

    //alege valoarea specular (pentru reflexii) din textura sau o valoare implicita medie (0.5)
    vec3 texSpec;
    if (useSpecularTex)
    {
        //extrage RGB din textura specular la coordonatele UV
        texSpec = texture(specularTexture, fTexCoords).rgb;
    }
    else
    {
        //foloseste o intensitate speculara implicita pe toate canalele (0.5, 0.5, 0.5)
        texSpec = vec3(0.5f);
    }

    //-------------------------1. LUMINA DIRECTIONALA (apus)
    //transforma directia luminii in eye space (w = 0.0f fiindca e vector de directie, nu punct)
    vec3 dirLightN = normalize(vec3(view * vec4(lightDir, 0.0f)));  //asigura ca vect are lung 1 pt calcule corect cu dot()-prod scalar

    //componenta ambientala (lumina de baza difuza)
    //lumina min peste tot ca zonele din umbra sa nu fie complet negre
    float ambientStrength = 0.25f;
    vec3 ambient = ambientStrength * lightColor * lightIntensity;   //lumina ambientala scalata cu culoarea si intensitate

    //componenta difuza (depinde de unghiul dintre normala suprafetei si directia luminii)
    //cat de direct bate lumina pe suprafata(produs scalar dintre normala si lumina)
    //max(...) elimin a valorile negative cand lumina vine din spatele suprafetei
    float diffCoeff = max(dot(normalEye, dirLightN), 0.0f);
    vec3 diffuse = diffCoeff * lightColor * lightIntensity;  //obtine inrensitate/culoare difuza a luminii directionale

    //componenta speculara (reflexia lucioasa spre camera)
    //calc directia in care se reflecta raza de lumina pe suprafata
    //foloseste -dirLightN pentru ca reflect() asteapta un vector care vine spre suprafata
    vec3 reflectDir = reflect(-dirLightN, normalEye);

    //cat de aliniata este reflexia cu directia spre camera (viewDir)
    //ridicata la puterea 32 pentru o reflexie concentrata
    float specCoeff = pow(max(dot(viewDir, reflectDir), 0.0f), 32.0f);

    //calculeaza stralucirea speculara finala 
    vec3 specular = 0.45f * specCoeff * lightColor * lightIntensity * texSpec;

    //combina lumina ambientala, difuza si speculara pentru sursa directionala
    //peste culoarea de baza a obiectului
    vec3 litColor = (ambient + diffuse) * texDiff + specular;

    //-------------------------2. LUMINA PUNCTIFORMA (felinare in eye space)
    //aduce pozitia sursei punctiforme in eye space (w = 1.0f deoarece este un punct, deci primeste si translatia)
    vec3 pointPosEye = vec3(view * model * vec4(pointLightPos, 1.0f));
     
    //vectorul de la fragmentul curent (fPosEye) catre pozitia sursei de lumina punctiforme
    vec3 toPoint = pointPosEye - fPosEye;
    
    //dist reala dintre fragment si sursa de lumina
    float dist = length(toPoint);
 
    //normalizeaza vectorul spre sursa de lumina pentru a obtine directia(lungime 1)
    vec3 pointDirN = normalize(toPoint);

    //atenuarea luminii odata cu distanta (factor constant + liniar + patratic)
    //scade treptat intensitatea luminii pe masura ce distanta (dist) creste
    float attenuation = 1.0f / (1.0f + 0.09f * dist + 0.032f * dist * dist);

    //difuza si speculara pentru lumina punctiforma, scalate cu atenuarea si intensitatea
    //cat de direct bate lumina punctiforma pe suprafata (0 daca e in spate)
    float pDiff = max(dot(normalEye, pointDirN), 0.0f);
    
    //directia razei reflectate de la lumina punctiforma pe suprafata
    vec3 pReflect = reflect(-pointDirN, normalEye);
 
    //intensitatea reflexiei speculare spre camera
    //24 - pata de lumine mai ok
    float pSpec = pow(max(dot(viewDir, pReflect), 0.0f), 24.0f);

    //aduna contributia luminii punctiforme (difuza + speculara * 0.35) peste culoarea deja iluminata
    litColor += ((pDiff * texDiff) + 0.35f * pSpec * texSpec) * pointLightColor * pointLightIntensity * attenuation;

    //-------------------------3. CEATA IN FUNCTIE DE DISTANTA FATA DE CAMERA
    //in eye space camera este la (0, 0, 0), deci distanta pana la camera este chiar lungimea lui fPosEye
    float camDist = length(fPosEye);

    //factorul de ceata exponential-patratic (0 = fara ceata, 1 = complet acoperit de ceata)
    //clamp limiteaza rezultatul in intervalul [0.0, 1.0] pentru a evita valori in afara intervalului
    float fogFactor = clamp(1.0f - exp(-pow(camDist * fogDensity, 2.0f)), 0.0f, 1.0f);

    //amesteca culoarea iluminata (limitata la 1.0) cu culoarea cetii pe baza fogFactor
    //min(litColor, 1.0f) previne suprasaturarea inainte de interpolarea liniara (mix) cu fogColor
    vec3 finalColor = mix(min(litColor, 1.0f), fogColor, fogFactor);

    //scrie culoarea finala RGBA (inclusiv alphaValue pentru transparenta)
    fColor = vec4(finalColor, alphaValue);
}