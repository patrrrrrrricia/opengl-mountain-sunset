#include "Model3D.hpp"
#include <map> //folosit pentru gruparea fetelor unui shape in functie de material_id

namespace gps
{
    //-----------------------------------------------MODEL 3D-----------------------------------------------
    //incarca modelul .obj si extrage automat folderul de baza din cale
    //desenarea unui model3D dintr un .obj
    void Model3D::LoadModel(std::string fileName)
    {
        //extrage tot ce se afla pana la ultimul '/' (inclusiv '/') ca folder de baza pentru fisierele .mtl si texturi
        std::string basePath = fileName.substr(0, fileName.find_last_of('/')) + "/";

        //apeleaza citirea efectiva a fisierului .obj cu basePath-ul extras
        ReadOBJ(fileName, basePath);
    }

    //varianta cu basePath dat explicit (utila cand textura sta in alt folder)
    void Model3D::LoadModel(std::string fileName, std::string basePath)
    {
        //citeste direct fisierul .obj folosind folderul de baza specificat explicit
        ReadOBJ(fileName, basePath);
    }

    //deseneaza fiecare mesh din model cu shader-ul dat
    void Model3D::Draw(gps::Shader shaderProgram)
    {
        //parcurge toate mesh-urile componente si le randeaza pe rand
        for (int i = 0; i < meshes.size(); i++)
            meshes[i].Draw(shaderProgram);
    }

    //citeste fisierul .obj cu tinyobj si construieste cate un Mesh pentru fiecare forma (shape) si material
    void Model3D::ReadOBJ(std::string fileName, std::string basePath)
    {
        //afiseaza in consola calea fisierului .obj in curs de incarcare
        std::cout << "Loading : " << fileName << std::endl;

        //structurile populate de tinyobjloader cu atributele (varfuri, normale, uv), forme si materiale
        tinyobj::attrib_t attrib;
        std::vector<tinyobj::shape_t> shapes;
        std::vector<tinyobj::material_t> materials;

        //stocheaza eventualele avertismente/erori si rezultatul incarcarii
        std::string err;
        bool ret = tinyobj::LoadObj(&attrib, &shapes, &materials, &err, fileName.c_str(), basePath.c_str(), GL_TRUE);

        //daca tinyobj a emis avertismente sau mesaje, le afiseaza in fluxul de erori
        if (!err.empty())
        {
            //afiseaza eventualele avertismente de la tinyobj
            std::cerr << err << std::endl;
        }

        //daca incarcarea fisierului .obj a esuat complet, opreste executia programului
        if (!ret)
        {
            exit(1);
        }

        //afiseaza in consola cate forme (shapes) si cate materiale au fost gasite
        std::cout << "# of shapes    : " << shapes.size() << std::endl;
        std::cout << "# of materials : " << materials.size() << std::endl;

        //parcurge fiecare obiect/parte din fisierul obj
        for (size_t s = 0; s < shapes.size(); s++)
        {
            //grupeaza fetele dupa material_id ca sa pastram culorile din .mtl pe fiecare parte
            std::map<int, std::vector<size_t>> facesByMat;

            //parcurge fiecare fata (poligon) din forma curenta
            for (size_t f = 0; f < shapes[s].mesh.num_face_vertices.size(); f++)
            {
                //presupune initial ca fata nu are material (-1)
                int matId = -1;

                //daca exista id de material inregistrat pentru aceasta fata, il preia
                if (f < shapes[s].mesh.material_ids.size())
                {
                    matId = shapes[s].mesh.material_ids[f];
                }

                //adauga indexul fetei f in lista corespunzatoare materialului matId
                facesByMat[matId].push_back(f);
            }

            //construieste cate un Mesh pentru fiecare grup de fete cu acelasi material
            for (auto& kv : facesByMat)
            {
                //id-ul materialului pentru grupul curent de fete
                int matId = kv.first;

                //colecteaza varfurile, indicii, texturile si culoarea difuza pentru acest sub-mesh
                std::vector<gps::Vertex> vertices;
                std::vector<GLuint> indices;
                std::vector<gps::Texture> textures;

                //culoare difuza implicita de rezerva (bej/gri deschis) daca nu exista material valid
                glm::vec3 matDiffuse(0.75f, 0.72f, 0.68f);

                //verifica daca exista material atasat si incarca culorile/texturile din .mtl
                if (matId != -1 && matId < (int)materials.size() && materials.size() > 0)
                {
                    //extrage componentele ambient, diffuse si specular ale materialului din .mtl
                    gps::Material currentMaterial;
                    currentMaterial.ambient = glm::vec3(materials[matId].ambient[0], materials[matId].ambient[1], materials[matId].ambient[2]);
                    currentMaterial.diffuse = glm::vec3(materials[matId].diffuse[0], materials[matId].diffuse[1], materials[matId].diffuse[2]);
                    currentMaterial.specular = glm::vec3(materials[matId].specular[0], materials[matId].specular[1], materials[matId].specular[2]);

                    //salveaza culoarea difuza (Kd) ca sa fie trimisa mai departe catre Mesh si shader
                    matDiffuse = currentMaterial.diffuse;

                    //------------------textura ambient - preia din materialul .mtl numele/calea fisierului de textura ambient (map_Ka)
                    std::string ambientTexturePath = materials[matId].ambient_texname;

                    //verifica daca materialul chiar are specificata o textura ambient (daca string-ul nu este gol)
                    if (!ambientTexturePath.empty())
                    {
                        //incarca (sau ia din cache) textura ambient si o adauga la lista mesh-ului
                        gps::Texture currentTexture;
                        //combina folderul de baza (basePath) cu calea texturii si eticheteaza tipul ca "ambientTexture" (folosit in shader)
                        currentTexture = LoadTexture(basePath + ambientTexturePath, "ambientTexture");
                        //adauga textura in vectorul textures al mesh-ului curent
                        textures.push_back(currentTexture);
                    }

                    //textura diffuse - preia din materialul .mtl numele/calea texturii diffuse (map_Kd, culoarea principala a suprafetei)
                    std::string diffuseTexturePath = materials[matId].diffuse_texname;

                    //verifica daca materialul are asociata o textura diffuse (daca string-ul nu este gol)
                    if (!diffuseTexturePath.empty())
                    {
                        //incarca (sau ia din cache) textura diffuse si o adauga la lista mesh-ului
                        gps::Texture currentTexture;

                        //construieste calea completa spre imagine si ii seteaza tipul "diffuseTexture" pentru a se potrivi cu uniform-ul din shader
                        currentTexture = LoadTexture(basePath + diffuseTexturePath, "diffuseTexture");

                        //salveaza textura in lista mesh-ului ca sa fie legata la desenare in Mesh::Draw()
                        textures.push_back(currentTexture);
                    }

                    //textura specular - preia din materialul .mtl numele/calea texturii specular (map_Ks, controleaza reflexiile lucioase)
                    std::string specularTexturePath = materials[matId].specular_texname;

                    //verifica daca materialul are specificata o textura specular (daca string-ul nu este gol)
                    if (!specularTexturePath.empty())
                    {
                        //incarca (sau ia din cache) textura specular si o adauga la lista mesh-ului
                        gps::Texture currentTexture;

                        //incarca textura de pe disc (sau o refoloseste din cache daca a mai fost incarcata) cu tipul "specularTexture"
                        currentTexture = LoadTexture(basePath + specularTexturePath, "specularTexture");

                        //adauga textura specular in vectorul de texturi al mesh-ului curent
                        textures.push_back(currentTexture);
                    }
                }

                //parcurge fetele grupate pentru materialul curent
                //contor separat pentru indicii din acest grup, deoarece fetele pot fi parcurse in alta ordine decat in .obj
                GLuint vertexCounter = 0;
                for (size_t f : kv.second)
                {
                    //numarul de varfuri al fetei f (de obicei 3 pentru triunghiuri)
                    int fv = shapes[s].mesh.num_face_vertices[f];

                    //calculeaza offset-ul real al fetei f in vectorul shapes[s].mesh.indices
                    size_t faceStart = 0;
                    for (size_t prevF = 0; prevF < f; prevF++)
                    {
                        faceStart += shapes[s].mesh.num_face_vertices[prevF];
                    }

                    //gps::Texture currentTexture = LoadTexture("index1.png", "ambientTexture");
                    //textures.push_back(currentTexture);

                    //parcurge varfurile fetei
                    for (int v = 0; v < fv; v++)
                    {
                        //ia indicii de pozitie, normala si uv pentru varful curent
                        tinyobj::index_t idx = shapes[s].mesh.indices[faceStart + v];

                        //extrage coordonatele 3D ale pozitiei varfului
                        float vx = attrib.vertices[3 * idx.vertex_index + 0];
                        float vy = attrib.vertices[3 * idx.vertex_index + 1];
                        float vz = attrib.vertices[3 * idx.vertex_index + 2];

                        //extrage normala varfului daca exista; altfel foloseste o normala implicita orientata in sus (0, 1, 0)
                        float nx, ny, nz;
                        if (idx.normal_index != -1)
                        {
                            //citeste componentele X, Y si Z ale normalei din vectorul attrib.normals (fiecare normala ocupa 3 float-uri)
                            nx = attrib.normals[3 * idx.normal_index + 0];
                            ny = attrib.normals[3 * idx.normal_index + 1];
                            nz = attrib.normals[3 * idx.normal_index + 2];
                        }
                        else
                        {
                            //daca modelul nu are normale definite pe acest varf, seteaza o normala implicita in sus (0, 1, 0)
                            nx = 0.0f;
                            ny = 1.0f;
                            nz = 0.0f;
                        }

                        //coordonate UV implicite (0, 0) in cazul in care varful nu are textura mapata
                        float tx = 0.0f;
                        float ty = 0.0f;

                        //nu toate obj-urile au coordonate de textura (uv)
                        if (idx.texcoord_index != -1)
                        {
                            tx = attrib.texcoords[2 * idx.texcoord_index + 0];
                            ty = attrib.texcoords[2 * idx.texcoord_index + 1];
                        }

                        //construieste vectorii GLM pentru pozitie, normala si coordonate de textura
                        glm::vec3 vertexPosition(vx, vy, vz);
                        glm::vec3 vertexNormal(nx, ny, nz);
                        glm::vec2 vertexTexCoords(tx, ty);

                        //asambleaza structura Vertex si o adauga in vectorul de varfuri
                        gps::Vertex currentVertex;
                        currentVertex.Position = vertexPosition;
                        currentVertex.Normal = vertexNormal;
                        currentVertex.TexCoords = vertexTexCoords;

                        vertices.push_back(currentVertex);

                        //aici se pun indici secventiali pe masura ce se adauga varfurile
                        indices.push_back(vertexCounter++);
                    }
                }

                //trimite varfurile, indicii, texturile si culoarea materialului catre Mesh (care face VAO/VBO/EBO)
                meshes.push_back(gps::Mesh(vertices, indices, textures));
            }
        }
    }

    //intoarce textura din cache daca a mai fost incarcata, altfel o citeste de pe disc
    gps::Texture Model3D::LoadTexture(std::string path, std::string type)
    {
        //cauta in vectorul loadedTextures daca textura cu aceasta cale a fost deja incarcata
        for (int i = 0; i < loadedTextures.size(); i++)
        {
            if (loadedTextures[i].path == path)
            {
                //deja incarcata, evitam duplicarea in memorie/gpu
                return loadedTextures[i];
            }
        }

        //daca nu e in cache, citeste imaginea de pe disc si creeaza textura OpenGL
        gps::Texture currentTexture;
        currentTexture.id = ReadTextureFromFile(path.c_str());
        currentTexture.type = std::string(type);
        currentTexture.path = path;

        //salveaza textura nou creata in cache pentru reutilizare viitoare
        loadedTextures.push_back(currentTexture);

        return currentTexture;
    }

    //incarca imaginea cu stb_image, o intoarce pe verticala si creeaza textura opengl
    GLuint Model3D::ReadTextureFromFile(const char* file_name)
    {
        //latimea (x), inaltimea (y) si numarul de canale (n) citite din fisierul imagine
        int x, y, n;

        //forteaza incarcarea a 4 canale (RGBA) indiferent de formatul original al imaginii
        int force_channels = 4;
        unsigned char* image_data = stbi_load(file_name, &x, &y, &n, force_channels);

        //daca imaginea nu s-a putut incarca, afiseaza eroare si intoarce 0 (false)
        if (!image_data)
        {
            fprintf(stderr, "ERROR: could not load %s\n", file_name);
            return false;
        }

        //avertisment daca dimensiunile nu sunt puteri ale lui 2
        if ((x & (x - 1)) != 0 || (y & (y - 1)) != 0)
        {
            fprintf(
                stderr, "WARNING: texture %s is not power-of-2 dimensions\n", file_name
            );
        }

        //in opengl coordonata y a texturii porneste de jos, spre deosebire de majoritatea imaginilor
        //inverseaza randurile pixelilor pe verticala (flip Y) direct in buffer-ul incarcat
        int width_in_bytes = x * 4;
        unsigned char* top = NULL;
        unsigned char* bottom = NULL;
        unsigned char temp = 0;
        int half_height = y / 2;

        //parcurge doar jumatatea de sus a imaginii (pana la y / 2) pentru a inversa imaginea pe verticala (flip Y)
        for (int row = 0; row < half_height; row++)
        {
            //pointer catre inceputul randului curent de sus (row) in buffer-ul RGBA
            top = image_data + row * width_in_bytes;

            //pointer catre inceputul randului simetric de jos (y - row - 1)
            bottom = image_data + (y - row - 1) * width_in_bytes;

            //interschimba toti octetii (R, G, B, A pentru fiecare pixel) dintre randul de sus si cel de jos
            for (int col = 0; col < width_in_bytes; col++)
            {
                //salveaza temporar octetul din randul de sus
                temp = *top;

                //copiaza octetul din randul de jos peste cel de sus
                *top = *bottom;

                //pune octetul salvat in randul de jos
                *bottom = temp;

                //avanseaza la urmatorul octet din randul de sus
                top++;

                //avanseaza la urmatorul octet din randul de jos
                bottom++;
            }
        }

        //genereaza, leaga si populeaza textura 2D in OpenGL
        GLuint textureID;
        glGenTextures(1, &textureID);
        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_SRGB, //GL_SRGB,//GL_RGBA,
            x,
            y,
            0,
            GL_RGBA,
            GL_UNSIGNED_BYTE,
            image_data
        );
        //genereaza nivelurile de mipmap pentru filtrare mai buna la distante diferite
        glGenerateMipmap(GL_TEXTURE_2D);

        //setari de wrap si filtrare pentru textura
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        //dezleaga textura 2D pentru a pastra starea OpenGL curata
        glBindTexture(GL_TEXTURE_2D, 0);

        //elibereaza memoria alocata de stb_image in RAM dupa ce datele au ajuns pe GPU
        stbi_image_free(image_data);

        return textureID;
    }

    //elibereaza texturile si bufferele opengl la distrugerea obiectului
    Model3D::~Model3D()
    {
        //sterge din GPU toate texturile incarcate de acest model
        for (size_t i = 0; i < loadedTextures.size(); i++)
        {
            glDeleteTextures(1, &loadedTextures.at(i).id);
        }

        //sterge bufferele VBO, EBO si VAO pentru fiecare mesh din model
        for (size_t i = 0; i < meshes.size(); i++)
        {
            GLuint VBO = meshes.at(i).getBuffers().VBO;
            GLuint EBO = meshes.at(i).getBuffers().EBO;
            GLuint VAO = meshes.at(i).getBuffers().VAO;
            glDeleteBuffers(1, &VBO);
            glDeleteBuffers(1, &EBO);
            glDeleteVertexArrays(1, &VAO);
        }
    }
}