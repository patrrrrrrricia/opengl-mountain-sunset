//
//  Shader.hpp
//  Lab3
//
//  Created by CGIS on 05/10/2016.
//  Copyright © 2016 CGIS. All rights reserved.
//

#ifndef Shader_hpp
#define Shader_hpp

#if defined (__APPLE__)
#define GL_SILENCE_DEPRECATION
#include <OpenGL/gl3.h>
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#include <fstream>
#include <sstream>
#include <iostream>

//-----------------------------------------------SHADER.HPP-----------------------------------------------
//fisierul header pt clasa gps::Shader, defineste interfata clasei ce campuri si metode pot fi apelate din afara
namespace gps
{

    //clasa care gestioneaza incarcarea, compilarea, legarea si activarea programului shader
    class Shader
    {

    public:
        //id-ul programului shader creat in opengl
        GLuint shaderProgram;

        //incarca, compileaza si leaga vertex shader-ul si fragment shader-ul
        void loadShader(std::string vertexShaderFileName, std::string fragmentShaderFileName);

        //activeaza programul shader pentru urmatoarele comenzi de randare
        void useShaderProgram();

    private:
        //citeste continutul unui fisier shader de pe disc
        // intr-un string
        std::string readShaderFile(std::string fileName);

        //verifica si afiseaza erorile de compilare pentru un shader
        void shaderCompileLog(GLuint shaderId);

        //verifica si afiseaza erorile de linking pentru programul shader
        void shaderLinkLog(GLuint shaderProgramId);
    };

}

#endif /* Shader_hpp */
