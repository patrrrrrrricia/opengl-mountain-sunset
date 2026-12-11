#ifndef Mesh_hpp
#define Mesh_hpp

#if defined (__APPLE__)
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#include <glm/glm.hpp>

#include "Shader.hpp"

#include <string>
#include <vector>
//-----------------------------------------------MESH.HPP-----------------------------------------------
//fis header pt partea de geometrie MESH a proiectului
namespace gps
{

    //reprezinta un singur varf (vertex) dintr-un obiect 3d
    struct Vertex
    {
        //pozitia in spatiul 3d (x, y, z)
        glm::vec3 Position;
        //vectorul normal (directia suprafetei, folosit la calcule de lumina)
        glm::vec3 Normal;
        //coordonatele de textura uv (u, v) pentru maparea texturii 2d
        glm::vec2 TexCoords;
    };

    //reprezinta o textura incarcata in opengl si asociata unui mesh
    struct Texture
    {
        //id-ul texturii generat de opengl pe gpu
        GLuint id;
        //tipul texturii (ex: ambientTexture, diffuseTexture, specularTexture)
        std::string type;
        //calea fisierului textura pe disc (utila pentru evitare incarcari duplicate)
        std::string path;
    };

    //proprietatile de material ale suprafetei pentru iluminare clasica (ambient, diffuse, specular)
    struct Material
    {
        glm::vec3 ambient;
        glm::vec3 diffuse;
        glm::vec3 specular;
    };

    //grupeaza id-urile obiectelor buffer opengl folosite la randarea mesh-ului
    struct Buffers
    {
        //vertex array object: memoreaza configurarea atributelor si bufferelor
        GLuint VAO;
        //vertex buffer object: stocheaza datele varfurilor (struct vertex)
        GLuint VBO;
        //element buffer object: stocheaza indicii care formeaza triunghiurile
        GLuint EBO;
    };

    //clasa care tine datele geometrice ale unui mesh si il deseneaza prin opengl
    class Mesh
    {

    public:
        //lista varfurilor ce compun geometria
        std::vector<Vertex> vertices;
        //lista indicilor (ordinea varfurilor pentru triunghiuri)
        std::vector<GLuint> indices;
        //lista texturilor aplicate pe acest mesh
        std::vector<Texture> textures;

        //constructorul care primeste geometria si texturile si initializeaza bufferele
        Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices, std::vector<Texture> textures);

        //returneaza id-urile bufferelor opengl (vao, vbo, ebo)
        Buffers getBuffers();

        //deseneaza mesh-ul folosind shader-ul si texturile lui
        void Draw(gps::Shader shader);

    private:
        //datele de randare (id-urile vao, vbo, ebo)
        Buffers buffers;

        //configureaza bufferele opengl si atributele varfurilor pe gpu
        void setupMesh();

    };

}
#endif /* Mesh_hpp */