//-----------------------------------------------------SKYBOX VERTEX SHADER-----------------------------------------------------
//ruleaza pe GPU pentru fiecare varf (vertex) al cubului de skybox (cele 36 de varfuri)
//calculeaza pozitia in clip space si transmite directia 3D (textureCoords) catre fragment shader

#version 410 core   //versiune limbaj GLSL

//atribut de intrare pentru fiecare varf al cubului (coordonatele locale x, y, z in [-1, 1])
//legat la layout-ul din SkyBox::InitSkyBox() (glVertexAttribPointer pe indexul 0)
layout(location = 0) in vec3 aPosition;

//variabila de iesire trimisa spre fragment shader-ul skybox-ului (interpolata pe triunghi)
//foloseste direct pozitia locala a cubului unitate ca vector de directie 3D pentru esantionarea cubemap-ului
out vec3 textureCoords;

//matrici uniform primite din C++ prin SkyBox::Draw() (prin glUniformMatrix4fv)
uniform mat4 projection; //aplica perspectiva/proiectia in clip space
uniform mat4 view;       //matricea view (in SkyBox::Draw() fara componenta de translatie a camerei)

void main()
{
    //transmite directia 3D catre fragment shader pentru a citi culoarea din textura samplerCube
    textureCoords = aPosition;

    //transforma varful cubului din spatiul local prin view si projection in clip space
    vec4 pos = projection * view * vec4(aPosition, 1.0);

    //forteaza coordonata Z pe valoarea W (dupa impartirea la w, adancimea NDC(coordonate normalizate de dispozitiv) devine 1.0 - cel mai indepartat plan) - spatiu final coord
    //astfel skybox-ul ramane in spatele tuturor obiectelor din scena (impreuna cu glDepthFunc(GL_LEQUAL))
    gl_Position = pos.xyww;
}