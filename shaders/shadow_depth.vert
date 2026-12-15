//--------------------------------------------------------VERTEX SHADER--------------------------------------------------------
// vertex shader pentru Pass 1 (Shadow Mapping): transforma varfurile geometriei din spatiul
// local in clip space-ul luminii directionale pentru a genera harta de adancime (depth map)
// nu avem nevoie de culori, normale sau coordonate de textura, deoarece ne intereseaza doar adancimea
#version 410 core

// pozitia locala a varfului primita din VBO (atributul 0)
//VBO - buffer ce stocheaza datele fragment shader
layout(location = 0) in vec3 vPosition;

//-------------valorile unifrom trimise din C++ spre shadere
// matricea combinata (proiectie * view) din perspectiva sursei de lumina
uniform mat4 lightSpaceMatrix;

// matricea model a obiectului curent (rotatie / scalare / animatie)
uniform mat4 model;

void main()
{
     //transforma varful din spatiul local direct in clip space-ul sursei de lumina(spatiul optinut dupa proiectie, inainte de / w si mapare de pixeli)
    //compara adancimea cu shaddow mapping pt ca GPU sa recunoasca daca e umbra
    //GPU trece in coord normalizate ca sa salveze adancimea si shadow mapping (transf 3D in spatiul luminii)
    gl_Position = lightSpaceMatrix * model * vec4(vPosition, 1.0f);
}