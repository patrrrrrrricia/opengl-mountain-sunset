#ifndef WINDOW_H
#define WINDOW_H

#if defined (__APPLE__)
#define GLFW_INCLUDE_GLCOREARB
#define GL_SILENCE_DEPRECATION
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <stdexcept>
#include <iostream>

//-----------------------------------------------WINDOW.H-----------------------------------------------
//fisierul header defineste structura WindowDimensions si e responsabula de crearea ferestrei aplicatiei
//stocheaza latimea si inaltimea ferestrei in pixeli
struct WindowDimensions
{
    int width;
    int height;
};

namespace gps
{

    //clasa care gestioneaza fereastra glfw, contextul opengl si dimensiunile ei
    class Window
    {

    public:
        //creeaza fereastra cu dimensiunile si titlul specificate (sau valorile implicite)
        void Create(int width = 800, int height = 600, const char* title = "OpenGL Project");

        //distruge fereastra si inchide glfw
        void Delete();

        //intoarce pointerul catre fereastra glfw
        GLFWwindow* getWindow();

        //intoarce dimensiunile curente ale ferestrei
        WindowDimensions getWindowDimensions();

        //actualizeaza dimensiunile salvate ale ferestrei (ex. la resize)
        void setWindowDimensions(WindowDimensions dimensions);

    private:
        //dimensiunile curente ale ferestrei
        WindowDimensions dimensions;

        //pointerul intern catre obiectul ferestrei glfw
        GLFWwindow* window;
    };
}

#endif //WINDOW_H