//
//  Shader.cpp
//  Lab3
//
//  Created by CGIS on 05/10/2016.
//  Copyright © 2016 CGIS. All rights reserved.
//

#include "Shader.hpp"

//-----------------------------------------------SHADER-----------------------------------------------
//incarca, compileaza si leaga programele shader(programele mai mici care ruleaza direct pe GPU) si le activeaza pt desenarea a ceva pe ecran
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
    void Shader::loadShader(std::string vertexShaderFileName, std::string fragmentShaderFileName)
    {

        //citeste, incarca sursa si compileaza vertex shader-ul
        std::string v = readShaderFile(vertexShaderFileName);
        const GLchar* vertexShaderString = v.c_str();
        GLuint vertexShader;
        vertexShader = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertexShader, 1, &vertexShaderString, NULL);
        glCompileShader(vertexShader);
        //verifica daca a aparut vreo eroare la compilarea vertex shader-ului
        shaderCompileLog(vertexShader);

        //citeste, incarca sursa si compileaza fragment shader-ul
        std::string f = readShaderFile(fragmentShaderFileName);
        const GLchar* fragmentShaderString = f.c_str();
        GLuint fragmentShader;
        fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragmentShader, 1, &fragmentShaderString, NULL);
        glCompileShader(fragmentShader);
        //verifica daca a aparut vreo eroare la compilarea fragment shader-ului
        shaderCompileLog(fragmentShader);

        //creeaza programul shader, ataseaza cele doua shadere si le leaga intre ele
        this->shaderProgram = glCreateProgram();
        glAttachShader(this->shaderProgram, vertexShader);
        glAttachShader(this->shaderProgram, fragmentShader);
        glLinkProgram(this->shaderProgram);
        //sterge obiectele shader individuale dupa ce au fost legate in program
        glDeleteShader(vertexShader);
        glDeleteShader(fragmentShader);
        //verifica erorile de linking
        shaderLinkLog(this->shaderProgram);
    }

    //activeaza acest program shader pentru urmatoarele comenzi de randare opengl
    void Shader::useShaderProgram()
    {

        glUseProgram(this->shaderProgram);
    }

}