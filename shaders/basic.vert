//---------------------------------------------------------VERTEX SHADER---------------------------------------------------------
//ruleaza pt fiecare varf(vertex) al unui model 3D si calculeaza poz finala pe ecran folosind matricele view, model, projection
//+date transmise catre shader(normale, transf, coord de textura)

#version 410 core   //versiune limbaj GLSL 

//atribute de intrare pentru fiecare varf (vertex) al modelului 3D
//legate la layout-ul buffer-elor
layout (location = 0) in vec3 vPosition;    //poz locala a vf (x, y, z)
layout (location = 1) in vec3 vNormal;      //vectorul normal local al varfului (directia perpendicularelor)
layout (location = 2) in vec2 vTexCoords;   //coordonatele de textura (u, v) asociate varfului

//variabile de iesire trimise din vertex shader spre fragment shader (interpolate pe triunghi)
out vec3 fPosition;         //poz transmisa mai departe catre fragment shader
out vec3 fNormal;           //normala transmisa mai departe catre fragment shader
out vec2 fTexCoords;        //coord de textura transmise mai departe catre fragment shader
out vec4 fPosLightSpace;    //pozitia varfului in spatiul luminii (pentru shadow mapping)

//matrici uniform primite din C++(prin glUniformMatrix4fv)
uniform mat4 model;         //transforma din spatiul local(Model Space) al obiectului in spatiul lumii (World Space)
uniform mat4 view;          //transforma din spatiul lumii(World Space) in spatiul camerei(View Space)
uniform mat4 projection;    //aplica perspectiva/proiectia in clip space(pt ecran)
uniform mat4 lightSpaceMatrix; //transforma din spatiul lumii in clip space-ul sursei de lumina (pentru shadow map)

void main()
{
    //trimite coordonatele locale, normala si coord u, v catre fragment shader
    fPosition = vPosition;
    fNormal = vNormal;
    fTexCoords = vTexCoords;

    //calculeaza pozitia in spatiul lumii si in spatiul luminii pentru shadow mapping
    vec4 worldPos = model * vec4(vPosition, 1.0f);
    fPosLightSpace = lightSpaceMatrix * worldPos;

    //calculeaza pozitia finala a varfului in clip space
    //de la dreapta la stanga: model -> view -> projection
    gl_Position = projection * view * worldPos;
}