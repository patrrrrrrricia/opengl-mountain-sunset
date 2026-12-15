//
//  SkyBox.cpp
//  Lab10(CubeMaps)
//
//  Created by CGIS on 16/12/2016.
//  Copyright © 2016 CGIS. All rights reserved.
//

//------------------------------------------------------------SKYBOX----------------------------------------------------------------
//un skybox este un cub mare care inconjoara intreaga scena 3D si ofera fundalul
//cerul, orizontul, norii, aurora boreala sau peisajul indepartat - fara ca utilizatorul sa poata „ajunge la marginea” lui
//                     pos y
//              neg x  TOP   pos x   pos z
//              LEFT  FRONT  RIGHT  BACK
//                   BOTTOM
//                    neg y
//cubul contine cele 6 texturi(imagini) care va incojura intreaga scena 3D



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

#include "SkyBox.hpp"

namespace gps
{
    //constructorul implicit al clasei SkyBox
    SkyBox::SkyBox()
    {

    }

    //incarca cele 6 texturi cubemap si initializeaza geometria (VAO/VBO) a cubului de skybox
    //VBO - bufferul ce stocheaza date
    //VAO - array ce arata CUM sa citite datele
    void SkyBox::Load(std::vector<const GLchar*> cubeMapFaces)
    {
        //incarca imaginile celor 6 fete intr-o textura de tip cubemap pe GPU(Graphics Processing Unit)
        cubemapTexture = LoadSkyBoxTextures(cubeMapFaces);
        //creeaza bufferele si atributele de varfuri pentru cubul skybox-ului
        InitSkyBox();
    }

    //randeaza skybox-ul folosind shaderul dedicat, matricea view fara translatie si proiectia
    void SkyBox::Draw(gps::Shader shader, glm::mat4 viewMatrix, glm::mat4 projectionMatrix)
    {
        //activeaza programul shader al skybox-ului inainte de a trimite variabilele uniform
        shader.useShaderProgram();

        //seteaza matricile view si projection
        //elimina translatia camerei (mat3 -> mat4) ca cerul sa ramana mereu la infinit fata de camera
        glm::mat4 transformedView = glm::mat4(glm::mat3(viewMatrix));

        //trimite matricea view modificata catre vertex shader
        glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(transformedView));

        //trimite matricea de proiectie catre vertex shader
        glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projectionMatrix));

        //permite fragmentelor cu adancime egala cu 1.0 (cel mai indepartat plan) sa treaca depth test-ul
        glDepthFunc(GL_LEQUAL);

        //leaga VAO-ul skybox-ului si textura cubemap pe unitatea de textura 0
        glBindVertexArray(skyboxVAO);
        glActiveTexture(GL_TEXTURE0);

        //leaga sampler-ul "skybox" din fragment shader la unitatea de textura GL_TEXTURE0
        glUniform1i(glGetUniformLocation(shader.shaderProgram, "skybox"), 0);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);

        //deseneaza cele 36 de varfuri (12 triunghiuri) ale cubului
        glDrawArrays(GL_TRIANGLES, 0, 36);

        //dezleaga VAO-ul dupa randare
        glBindVertexArray(0);

        //revine la functia implicita de comparare a adancimii pentru restul scenei
        glDepthFunc(GL_LESS);
    }

    //incarca cele 6 imagini ale fetei cubemap si returneaza ID-ul texturii OpenGL create
    GLuint SkyBox::LoadSkyBoxTextures(std::vector<const GLchar*> skyBoxFaces)
    {
        //genereaza ID-ul texturii cubemap pe GPU
        GLuint textureID;
        glGenTextures(1, &textureID);

        //selecteaza unitatea de textura 0 pentru incarcare
        glActiveTexture(GL_TEXTURE0);

        int width, height, n;
        unsigned char* image;

        //forteaza citirea a 3 canale de culoare (RGB) pentru fiecare fata
        int force_channels = 3;

        //leaga textura nou creata ca textura de tip cubemap
        glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

        //parcurge cele 6 fete (+X, -X, +Y, -Y, +Z, -Z) in ordinea constantelor OpenGL
        for (GLuint i = 0; i < skyBoxFaces.size(); i++)
        {
            //incarca fisierul imagine de pe disc folosind stb_image
            image = stbi_load(skyBoxFaces[i], &width, &height, &n, force_channels);
            if (!image)
            {
                //afiseaza mesaj de eroare daca fisierul nu a putut fi incarcat
                fprintf(stderr, "ERROR: could not load %s\n", skyBoxFaces[i]);
                return false;
            }
            //incarca datele pixelilor in fata corespunzatoare a cubemap-ului pe GPU
            glTexImage2D(
                GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0,
                GL_RGB, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image
            );
        }
        //seteaza filtrarea liniara la marire si micsorare pentru tranzitii netede
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);

        //seteaza modul clamp-to-edge pe cele 3 axe (S, T, R) ca sa nu apara linii pe marginile cubului
        //legaturile intre cele 6 imag
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

        //dezleaga textura cubemap dupa configurare
        glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

        return textureID;
    }

    //initializeaza VAO-ul si VBO-ul cu coordonatele celor 36 de varfuri ale cubului unitate
    void SkyBox::InitSkyBox()
    {
        //varfurile cubului (x, y, z) in coordonate locale [-1, 1]
        //36 de varfuri (cate 3 coordonate x, y, z per varf = 12 triunghiuri, cate 2 triunghiuri pe fiecare dintre cele 6 fete)
        //-------------axa x(orizontal)
        //centru e 0,0
        //margine stanga e -1.0
        //margine dreapta e 1.0
        //-------------axa y(vertical)
        //centru e 0,0
        //margine jos e -1.0
        //margine sus e 1.0
        //-------------axa z(adancime)
        //pe 2D va fi mereu pe 0
        GLfloat skyboxVertices[] =
        {
            //fata din spate (z = -1.0f): triunghiul 1 (stanga-sus, stanga-jos, dreapta-jos)
            -1.0f,  1.0f, -1.0f,
            -1.0f, -1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,
           //fata din spate (z = -1.0f): triunghiul 2 (dreapta-jos, dreapta-sus, stanga-sus)
             1.0f, -1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,

           //fata din stanga (x = -1.0f): triunghiul 1
            -1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f, -1.0f,
            -1.0f,  1.0f, -1.0f,
           //fata din stanga (x = -1.0f): triunghiul 2
            -1.0f,  1.0f, -1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,

           //fata din dreapta (x = 1.0f): triunghiul 1
             1.0f, -1.0f, -1.0f,
             1.0f, -1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
           //fata din dreapta (x = 1.0f): triunghiul 2
             1.0f,  1.0f,  1.0f,
             1.0f,  1.0f, -1.0f,
             1.0f, -1.0f, -1.0f,

           //fata din fata (z = 1.0f): triunghiul 1
            -1.0f, -1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
             1.0f,  1.0f,  1.0f,
           //fata din fata (z = 1.0f): triunghiul 2
             1.0f,  1.0f,  1.0f,
             1.0f, -1.0f,  1.0f,
            -1.0f, -1.0f,  1.0f,

           //fata de sus (y = 1.0f): triunghiul 1
            -1.0f,  1.0f, -1.0f,
             1.0f,  1.0f, -1.0f,
             1.0f,  1.0f,  1.0f,
           //fata de sus (y = 1.0f): triunghiul 2
             1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f,  1.0f,
            -1.0f,  1.0f, -1.0f,

            //fata de jos (y = -1.0f): triunghiul 1
            -1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f, -1.0f,
            //fata de jos (y = -1.0f): triunghiul 2
             1.0f, -1.0f, -1.0f,
            -1.0f, -1.0f,  1.0f,
             1.0f, -1.0f,  1.0f
        };
        //genereaza si leaga VAO-ul si VBO-ul pentru geometria skybox-ului
        glGenVertexArrays(1, &(this->skyboxVAO));
        glGenBuffers(1, &skyboxVBO);

        glBindVertexArray(skyboxVAO);
        glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
        //copiaza coordonatele varfurilor in buffer-ul GPU
        glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);

        //activeaza atributul 0 (pozitia varfului: 3 float-uri per varf)
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(GLfloat), (GLvoid*)0);

        //dezleaga VAO-ul dupa configurare
        glBindVertexArray(0);
    }

    //returneaza ID-ul texturii cubemap incarcate
    GLuint SkyBox::GetTextureId()
    {
        return cubemapTexture;
    }
}
