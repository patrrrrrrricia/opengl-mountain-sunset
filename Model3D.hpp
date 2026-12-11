#ifndef Model3D_hpp
#define Model3D_hpp

#include "Mesh.hpp"

#include "tiny_obj_loader.h"
#include "stb_image.h"

#include <iostream>
#include <string>
#include <vector>

//-----------------------------------------------MODEL3D.HPP-----------------------------------------------
//defineste interfata clasei gps::Model3D(spune restul prog. ce metode, clasa, ce date ascunde in interior si de ce biblioteci/fisiere depinde
namespace gps
{

    //clasa care incarca un model 3d (.obj), ii tine mesh-urile si texturile si il deseneaza
    class Model3D
    {

    public:
        //elibereaza bufferele si texturile opengl la distrugerea obiectului
        ~Model3D();

        //incarca modelul .obj si deduce automat folderul din calea fisierului
        void LoadModel(std::string fileName);

        //incarca modelul .obj folosind un folder de baza dat explicit
        void LoadModel(std::string fileName, std::string basePath);

        //deseneaza toate mesh-urile componente cu shader-ul primit
        void Draw(gps::Shader shaderProgram);

    private:
        //partile componente (mesh-urile) din care este format modelul
        std::vector<gps::Mesh> meshes;
        //texturile deja incarcate, pastrate pentru a evita incarcarile duplicate
        std::vector<gps::Texture> loadedTextures;

        //parseaza fisierul .obj si construieste obiectele Mesh si texturile asociate
        void ReadOBJ(std::string fileName, std::string basePath);

        //returneaza o textura deja incarcata sau o citeste de pe disc daca nu exista
        gps::Texture LoadTexture(std::string path, std::string type);

        //incarca imaginea de pe disc si creeaza textura 2D in memoria opengl
        GLuint ReadTextureFromFile(const char* file_name);
    };
}

#endif /* Model3D_hpp */