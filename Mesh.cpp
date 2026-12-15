#include "Mesh.hpp"  

namespace gps
{
    //-----------------------------------------------CONSTRUCTOR CLASA MESH-----------------------------------------------
    //face legatura intre datele geometrice din memorie (RAM) si bufferele OpenGL de pe placa video (VRAM) (VAO, VBO, EBO)
    //apoi le deseneaza pe ecran cu ajutorul unui shader
    //primeste varfurile, indicii triunghiurilor si texturile si pregateste imediat bufferele opengl pe gpu
    Mesh::Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices, std::vector<Texture> textures)
    {
        //salveaza datele geometrice si texturile in membrii obiectului
        this->vertices = vertices;
        this->indices = indices;
        this->textures = textures;

        //creeaza si populeaza vao, vbo si ebo pentru acest mesh
        this->setupMesh();
    }

    //returneaza structura cu id-urile bufferelor opengl (vao, vbo, ebo)
    Buffers Mesh::getBuffers()
    {
        return this->buffers;
    }

    //deseneaza mesh-ul pe ecran folosind shader-ul primit si texturile asociate
    void Mesh::Draw(gps::Shader shader)
    {
        //!!!!!!!!!activeaza programul shader (vertex + fragment shader)
        shader.useShaderProgram();

        //leaga fiecare textura la un slot de textura opengl si o trimite in shader
        for (GLuint i = 0; i < textures.size(); i++)
        {
            //alege unitatea de textura i (gl_texture0, gl_texture1 etc.)
            glActiveTexture(GL_TEXTURE0 + i);
            //spune shader-ului (prin variabila uniform cu numele tipului texturii) sa foloseasca slotul i
            glUniform1i(glGetUniformLocation(shader.shaderProgram, this->textures[i].type.c_str()), i);
            //leaga textura 2d curenta pe slotul activ
            glBindTexture(GL_TEXTURE_2D, this->textures[i].id);
        }

        //activeaza vao-ul mesh-ului (care tine minte layout-ul atributelor si bufferele)
        glBindVertexArray(this->buffers.VAO);

        //deseneaza triunghiurile folosind vectorul de indici (ebo)
        glDrawElements(GL_TRIANGLES, (GLsizei)this->indices.size(), GL_UNSIGNED_INT, 0);

        //dezleaga vao-ul ca sa nu fie modificat accidental mai departe
        glBindVertexArray(0);

        //curata/dezleaga texturile de pe sloturile folosite dupa desenare
        for (GLuint i = 0; i < this->textures.size(); i++)
        {
            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, 0);
        }
    }

    //initializeaza obiectele opengl (vao, vbo, ebo) si descrie cum sunt asezate datele in vertex
    void Mesh::setupMesh()
    {
        //genereaza id-urile pentru vertex array object (vao), vertex buffer (vbo) si element buffer (ebo)
        glGenVertexArrays(1, &this->buffers.VAO);
        glGenBuffers(1, &this->buffers.VBO);
        glGenBuffers(1, &this->buffers.EBO);

        //incepe configurarea vao-ului curent
        glBindVertexArray(this->buffers.VAO);

        //incarca datele varfurilor (pozitii, normale, coordonate de textura) in vbo
        glBindBuffer(GL_ARRAY_BUFFER, this->buffers.VBO);
        glBufferData(GL_ARRAY_BUFFER, this->vertices.size() * sizeof(Vertex), &this->vertices[0], GL_STATIC_DRAW);

        //incarca indicii (ordinea varfurilor pentru triunghiuri) in ebo
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->buffers.EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, this->indices.size() * sizeof(GLuint), &this->indices[0], GL_STATIC_DRAW);

        //spune opengl-ului cum sa citeasca fiecare camp din structura vertex:

        //atributul 0: pozitia varfului (3 float-uri: x, y, z), incepe la offset 0
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)0);

        //atributul 1: normala varfului (3 float-uri: nx, ny, nz), folosita la iluminare
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, Normal));

        //atributul 2: coordonatele de textura / uv (2 float-uri: u, v)
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, TexCoords));

        //inchide configurarea vao-ului
        glBindVertexArray(0);
    }
}