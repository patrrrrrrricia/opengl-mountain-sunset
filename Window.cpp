#include "Window.h"


//-----------------------------------------------WINDOW------------------------------------------------
//implementeaza metodele clasei gps::Window si se ocupa de pregatirea ferestrei si a contextului OpenGL iainte de desena scena 3D
namespace gps
{

    //initializeaza glfw, seteaza versiunea/optiunile opengl, creeaza fereastra si incarca glew
    void Window::Create(int width, int height, const char* title)
    {
        //porneste biblioteca glfw; arunca exceptie daca initializarea esueaza
        if (!glfwInit())
        {
            throw std::runtime_error("Could not start GLFW3!");
        }

        //seteaza versiunea opengl 4.1 core profile
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        //scalare automata pentru ecrane cu dpi diferit
        glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

        //activeaza suportul pentru framebuffer srgb
        glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);

        //activeaza msaa (antialiasing cu 4 esantioane)
        glfwWindowHint(GLFW_SAMPLES, 4);


        //creeaza fereastra glfw
        this->window = glfwCreateWindow(width, height, title, NULL, NULL);
        if (!this->window)
        {
            throw std::runtime_error("Could not create GLFW3 window!");
        }

        //face contextul opengl al acestei ferestre activ pe thread-ul curent
        glfwMakeContextCurrent(window);

        //activeaza vsync (sincronizare cu rata de refresh a monitorului)
        glfwSwapInterval(1);

#if not defined (__APPLE__)
        //initializeaza glew pentru a incarca functiile opengl moderne
        glewExperimental = GL_TRUE;
        glewInit();
#endif

        //afiseaza in consola placa video (renderer) si versiunea opengl folosita
        const GLubyte* renderer = glGetString(GL_RENDERER); //get renderer string
        const GLubyte* version = glGetString(GL_VERSION); //version as a string
        std::cout << "Renderer: " << renderer << std::endl;
        std::cout << "OpenGL version: " << version << std::endl;

        //salveaza dimensiunea reala a framebuffer-ului (important pe ecrane retina/hidpi)
        glfwGetFramebufferSize(window, &this->dimensions.width, &this->dimensions.height);
    }

    //distruge fereastra glfw si inchide biblioteca glfw
    void Window::Delete()
    {
        if (window)
            glfwDestroyWindow(window);
        //inchide contextul gl si elibereaza resursele glfw
        glfwTerminate();
    }

    //returneaza pointerul catre fereastra glfw
    GLFWwindow* Window::getWindow()
    {
        return this->window;
    }

    //returneaza dimensiunile curente ale ferestrei
    WindowDimensions Window::getWindowDimensions()
    {
        return this->dimensions;
    }

    //actualizeaza dimensiunile ferestrei salvate in obiect
    void Window::setWindowDimensions(WindowDimensions dimensions)
    {
        this->dimensions = dimensions;
    }
}
