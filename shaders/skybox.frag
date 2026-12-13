//----------------------------------------------------SKYBOX FRAGMENT SHADER----------------------------------------------------
//ruleaza pe GPU(Graphics Processing Unit) pentru fiecare fragment (pixel potential) al cubului de skybox rasterizat
//esantioneaza culoarea cerului dintr-o textura de tip cubemap pe baza directiei 3D (textureCoords)

#version 410 core   //versiune limbaj GLSL

//variabila de intrare primita din vertex shader-ul skybox-ului (interpolata pe suprafata triunghiului)
//reprezinta vectorul de directie 3D din centrul cubului spre varful/fragmentul curent (nu coordonate 2D UV)
in vec3 textureCoords;

//variabila de iesire a fragment shader-ului (culoarea finala RGBA a pixelului din fundal)
out vec4 fragColor;

//textura cubemap (cele 6 fete: +X, -X, +Y, -Y, +Z, -Z) trimisa din C++ pe unitatea de textura 0
uniform samplerCube skybox;

void main()
{
    //citeste (esantioneaza) culoarea RGBA din textura cubemap pe directia data de vectorul 3D textureCoords
    //OpenGL alege automat fata cubului careia ii corespunde directia si interpoleaza pixelii
    fragColor = texture(skybox, textureCoords);
}