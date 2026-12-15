//
//  Shader.cpp
//  Lab3
//
//  Created by CGIS on 05/10/2016.
//  Copyright © 2016 CGIS. All rights reserved.
//

#include "Shader.hpp"

//-----------------------------------------------SHADER-----------------------------------------------
//incarca, compileaza si leaga programele shader(programele mai mici care ruleaza direct pe GPU)
// i le activeaza pt desenarea a ceva pe ecran
namespace gps
{
    //citeste tot continutul unui fisier shader de pe disc si il intoarce ca string
    std::string Shader::readShaderFile(std::string fileName)
    {

        std::ifstream shaderFile;
        std::string shaderString;

        //deschide fisierul shader
        shaderFile.open(fileName);

        std::stringstream shaderStringStream;

        //copiaza continutul fisierului in stream
        shaderStringStream << shaderFile.rdbuf();

        //inchide fisierul dupa citire
        shaderFile.close();

        //transforma stream-ul intr-un std::string
        shaderString = shaderStringStream.str();
        return shaderString;
    }

    //verifica daca un shader individual s-a compilat fara erori
    void Shader::shaderCompileLog(GLuint shaderId)
    {

        GLint success;
        GLchar infoLog[512];

        //interogheaza starea compilarii shader-ului
        glGetShaderiv(shaderId, GL_COMPILE_STATUS, &success);

        if (!success)
        {

            //afiseaza log-ul de eroare daca compilarea a esuat
            glGetShaderInfoLog(shaderId, 512, NULL, infoLog);
            std::cout << "Shader compilation error\n" << infoLog << std::endl;
        }
    }

    //verifica daca programul shader complet s-a legat corect (linking)
    void Shader::shaderLinkLog(GLuint shaderProgramId)
    {

        GLint success;
        GLchar infoLog[512];

        //interogheaza starea de linking a programului
        glGetProgramiv(shaderProgramId, GL_LINK_STATUS, &success);
        if (!success)
        {
            //afiseaza mesajul de eroare la linking
            glGetProgramInfoLog(shaderProgram, 512, NULL, infoLog);
            std::cout << "Shader linking error\n" << infoLog << std::endl;
        }
    }

//incarca, compileaza si leaga vertex shader-ul si fragment shader-ul intr-un program opengl
//incarca din fisier, compileaza pe GPU si leaga vertex shader-ul si fragment shader-ul
//intr-un program shader complet (folosit apoi la randarea scenei)
 void Shader::loadShader(std::string vertexShaderFileName, std::string fragmentShaderFileName)
    {
        //--- 1. VERTEX SHADER (proceseaza varfurile / pozitiile in spatiu) ---
        //citeste codul sursa GLSL al vertex shader-ului de pe disc (ex: shaders/basic.vert)
        std::string v = readShaderFile(vertexShaderFileName);
        //converteste sirul C++ std::string intr-un pointer C compatibil cu functiile OpenGL
        const GLchar* vertexShaderString = v.c_str();
        //creeaza un obiect shader gol de tip vertex shader pe GPU si ii retine ID-ul
        GLuint vertexShader;
        vertexShader = glCreateShader(GL_VERTEX_SHADER);
        //asociaza codul sursa citit obiectului vertexShader (1 sir de caractere, lungime determinata automat prin NULL)
        glShaderSource(vertexShader, 1, &vertexShaderString, NULL);
        //compileaza codul GLSL al vertex shader-ului pe placa video
        glCompileShader(vertexShader);
        //verifica log-ul de compilare si afiseaza eventualele erori GLSL din vertex shader
        shaderCompileLog(vertexShader);

        //--- 2. FRAGMENT SHADER (calculeaza culoarea finala a fiecarui pixel / fragment) ---
        //citeste codul sursa GLSL al fragment shader-ului de pe disc (ex: shaders/basic.frag)
        std::string f = readShaderFile(fragmentShaderFileName);
        //converteste continutul shader-ului intr-un sir de caractere const GLchar*
        const GLchar* fragmentShaderString = f.c_str();
        //creeaza un obiect shader gol de tip fragment shader pe GPU si ii retine ID-ul
        GLuint fragmentShader;
        fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        //trimite codul sursa al fragment shader-ului catre OpenGL
        glShaderSource(fragmentShader, 1, &fragmentShaderString, NULL);
        //compileaza fragment shader-ul pe GPU
        glCompileShader(fragmentShader);
        //verifica daca au aparut erori la compilarea fragment shader-ului
        shaderCompileLog(fragmentShader);

        //--- 3. PROGRAM SHADER (leaga cele doua etape intr-un pipeline complet) ---
        //creeaza un program OpenGL gol in care vor fi legate shader-ele compilate
        this->shaderProgram = glCreateProgram();
        //ataseaza vertex shader-ul si fragment shader-ul la programul creat
        glAttachShader(this->shaderProgram, vertexShader);
        glAttachShader(this->shaderProgram, fragmentShader);
        //leaga (linkeaza) shader-ele astfel incat iesirile vertex shader-ului sa se potriveasca cu intrarile fragment shader-ului
        glLinkProgram(this->shaderProgram);
        //dupa linking, obiectele shader individuale nu mai sunt necesare separat si pot fi sterse de pe GPU
        //(raman incluse in this->shaderProgram)
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        //verifica daca au aparut erori la etapa de linking a programului shader
        shaderLinkLog(this->shaderProgram);
    }

    //activeaza acest program shader pentru urmatoarele comenzi de randare opengl
    void Shader::useShaderProgram()
    {

        glUseProgram(this->shaderProgram);
    }

}