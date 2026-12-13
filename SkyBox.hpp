//
//  SkyBox.hpp
//  Lab10(CubeMaps)
//
//  Created by CGIS on 16/12/2016.
//  Copyright © 2016 CGIS. All rights reserved.
//

//------------------------------------------------------------SKYBOX.hpp----------------------------------------------------------------
//clasa header pt skybox din skybox.cpp



//------------------------------------------------------------VAO vs VBO---------------------------------------------------------------
//
// --------------VBO (Vertex Buffer Object)
//buffer de memorie pe GPU (placa video) in care se copiaza datele brute ale varfurilor(de exemplu coordonatele x, y, z din skyboxVertices[])
//fara VBO, la fiecare cadru (frame) ar trebui retrimise datele din memoria RAM a CPU-ului spre GPU, ceea ce ar incetini randarea
//
// --------------VAO (Vertex Array Object)
//obiect pe GPU care retine "reteta" / configuratia modului in care sunt citite datele din buffer
//(de exemplu: atributul 0 este activat, citeste 3 valori float per varf, fara normalizare, la ce pas/stride etc.)
//astfel, la fiecare cadru in SkyBox::Draw(), este suficient legat doar VAO-ul (glBindVertexArray(skyboxVAO)) si sapelat
//glDrawArrays(), fara a reface apelurile de configurare a atributelor de fiecare data
//
// --------------PT SKYBOX (in SkyBox::InitSkyBox() si SkyBox::Draw())?
//geometria cubului skybox (36 de varfuri = 12 triunghiuri) este fixa in timpul rularii
//prin urmare, incarcam o singura data cele 36 de varfuri in skyboxVBO si salveaza configurarea lor in skyboxVAO,
//iar in bucla de randare (renderScene -> mySkyBox.Draw) deseneaza rapid si curat cubemap-ul in jurul scenei
#ifndef SkyBox_hpp
#define SkyBox_hpp

//include-uri pentru compilarea/folosirea shaderelor si incarcarea imaginilor (stb_image)
#include "Shader.hpp"
#include "stb_image.h"

//include-uri GLM pentru vectori si matrici (folosite la view, projection si pointeri catre uniforme)
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

//include-uri standard pentru lista de cai catre cele 6 fete si afisarea erorilor in consola
#include <vector>
#include <stdio.h>

namespace gps
{
    //reprezinta un cubemap skybox care inconjoara scena 3D
    class SkyBox
    {
    public:
        //constructorul implicit
        SkyBox();

        //incarca cele 6 imagini ale fetelor cubemap si initializeaza geometria (VAO/VBO) skybox-ului
        void Load(std::vector<const GLchar*> cubeMapFaces);

        //randeaza skybox-ul folosind shaderul dedicat, matricea view (fara translatie) si matricea de proiectie
        void Draw(gps::Shader shader, glm::mat4 viewMatrix, glm::mat4 projectionMatrix);

        //returneaza ID-ul texturii OpenGL cubemap incarcate pe GPU
        GLuint GetTextureId();

    private:
        //ID-ul Vertex Array Object-ului (retine configurarea atributelor varfurilor)
        GLuint skyboxVAO;

        //ID-ul Vertex Buffer Object-ului (stocheaza coordonatele celor 36 de varfuri ale cubului pe GPU)
        GLuint skyboxVBO;

        //ID-ul texturii de tip GL_TEXTURE_CUBE_MAP
        GLuint cubemapTexture;

        //incarca cele 6 fisiere imagine pe disc si le trimite in textura cubemap pe GPU
        GLuint LoadSkyBoxTextures(std::vector<const GLchar*> cubeMapFaces);

        //creeaza VAO-ul si VBO-ul cu varfurile cubului unitate [-1, 1]
        void InitSkyBox();
    };
}

#endif /* SkyBox_hpp */