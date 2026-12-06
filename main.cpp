#if defined (__APPLE__)
#define GLFW_INCLUDE_GLCOREARB
#define GL_SILENCE_DEPRECATION
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Window.h"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Model3D.hpp"

#include <iostream>

// fereastra aplicatiei
gps::Window myWindow;

// matricile de transformare
glm::mat4 model;
glm::mat4 view;
glm::mat4 projection;
glm::mat3 normalMatrix;

// parametrii luminii de apus
glm::vec3 lightDir;
glm::vec3 lightColor;

// locatiile uniformelor din shader
GLint modelLoc;
GLint viewLoc;
GLint projectionLoc;
GLint normalMatrixLoc;
GLint lightDirLoc;
GLint lightColorLoc;

// camera din scena
gps::Camera myCamera(
    glm::vec3(0.0f, 2.0f, 8.0f),
    glm::vec3(0.0f, 1.5f, 0.0f),
    glm::vec3(0.0f, 1.0f, 0.0f)
);

GLfloat cameraSpeed = 0.1f;
GLboolean pressedKeys[1024];

// ------------ explicare adaugare -----------
// variabile pentru urmarirea mouse-ului si calculul unghiurilor de rotatie ale camerei
bool firstMouse = true;
double lastX = 512.0;
double lastY = 384.0;
float yaw = -90.0f;
float pitch = 0.0f;
// ------------ explicare adaugare -----------

// modelele 3d si variabilele pentru animatie
gps::Model3D sceneBase;
// ------------ explicare adaugare -----------
// modele suplimentare si unghiuri pentru rotatia scenei si animatia unui obiect (ex. anemometru)
gps::Model3D spinner;
gps::Model3D windowGlass;
GLfloat spinnerAngle = 0.0f;
GLfloat angle = 0.0f;
// ------------ explicare adaugare -----------

// shaderul principal
gps::Shader myBasicShader;

// verifica erorile openGL si le afiseaza in consola
GLenum glCheckError_(const char* file, int line)
{
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR) {
        std::string error;
        switch (errorCode) {
        case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
        case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
        case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
        case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
        case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
        }
        std::cout << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

// ------------ explicare adaugare -----------
// functie ajutatoare care actualizeaza matricea view in shader si recalculeaza normalMatrix
void updateViewAndNormal(const glm::mat4& objModel) {
    view = myCamera.getViewMatrix();
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    normalMatrix = glm::mat3(glm::inverseTranspose(view * objModel));
}
// ------------ explicare adaugare -----------

// ------------ explicare adaugare -----------
// callback la redimensionarea ferestrei: actualizeaza viewport-ul si matricea de proiectie
void windowResizeCallback(GLFWwindow* window, int width, int height) {
    if (height == 0) height = 1;
    myWindow.setWindowDimensions({ width, height });
    glViewport(0, 0, width, height);

    projection = glm::perspective(
        glm::radians(45.0f),
        (float)width / (float)height,
        0.1f,
        200.0f
    );
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
}
// ------------ explicare adaugare -----------

// callback pentru tastele apasate sau eliberate
void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

    if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) {
            pressedKeys[key] = true;
        }
        else if (action == GLFW_RELEASE) {
            pressedKeys[key] = false;
        }
    }
}

// ------------ explicare adaugare -----------
// callback pentru miscarea mouse-ului: roteste camera cat timp butonul stang este tinut apasat
void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = static_cast<float>(xpos - lastX);
    float yoffset = static_cast<float>(lastY - ypos);
    lastX = xpos;
    lastY = ypos;

    if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
        const float sensitivity = 0.1f;
        yaw += xoffset * sensitivity;
        pitch += yoffset * sensitivity;

        if (pitch > 89.0f) pitch = 89.0f;
        if (pitch < -89.0f) pitch = -89.0f;

        myCamera.rotate(pitch, yaw);
        updateViewAndNormal(model);
    }
}
// ------------ explicare adaugare -----------

// proceseaza deplasarea camerei, rotatia obiectului principal si animatia continua
void processMovement() {
    bool moved = false;

    if (pressedKeys[GLFW_KEY_W]) {
        myCamera.move(gps::MOVE_FORWARD, cameraSpeed);
        moved = true;
    }
    if (pressedKeys[GLFW_KEY_S]) {
        myCamera.move(gps::MOVE_BACKWARD, cameraSpeed);
        moved = true;
    }
    if (pressedKeys[GLFW_KEY_A]) {
        myCamera.move(gps::MOVE_LEFT, cameraSpeed);
        moved = true;
    }
    if (pressedKeys[GLFW_KEY_D]) {
        myCamera.move(gps::MOVE_RIGHT, cameraSpeed);
        moved = true;
    }
    if (pressedKeys[GLFW_KEY_Q]) {
        angle -= 1.0f;
        model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
        moved = true;
    }
    if (pressedKeys[GLFW_KEY_E]) {
        angle += 1.0f;
        model = glm::rotate(glm::mat4(1.0f), glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));
        moved = true;
    }

    // ------------ explicare adaugare -----------
    // actualizeaza view si normalMatrix doar cand a avut loc o miscare sau rotatie
    if (moved) {
        updateViewAndNormal(model);
    }

    // incrementeaza continuu unghiul pentru animatia obiectului mobil
    spinnerAngle += 0.8f;
    if (spinnerAngle >= 360.0f) spinnerAngle -= 360.0f;
    // ------------ explicare adaugare -----------
}

// creeaza fereastra openGL
void initOpenGLWindow() {
    myWindow.Create(1024, 768, "OpenGL Mountain Sunset");
}

// inregistreaza functiile callback pentru fereastra, tastatura si mouse
void setWindowCallbacks() {
    glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
}

// initializeaza starile openGL (culoare fundal, depth test, face culling, srgb)
void initOpenGLState() {
    // culoare calda de fundal potrivita pentru apus
    glClearColor(0.85f, 0.42f, 0.25f, 1.0f);
    glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
    glEnable(GL_FRAMEBUFFER_SRGB);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
}

// incarca modelele 3d din fisierele .obj
void initModels() {
    // inlocuieste cu caile reale catre modelele tale .obj
    sceneBase.LoadModel("models/scene_base/scene-base.obj");
    spinner.LoadModel("models/anemometer_spinner/anemometer-spinner.obj");
    windowGlass.LoadModel("models/window_glass/window-glass.obj");
}

// incarca si compileaza vertex si fragment shader-ul
void initShaders() {
    myBasicShader.loadShader(
        "shaders/basic.vert",
        "shaders/basic.frag"
    );
}

// initializeaza matricile si uniformele de iluminare in shader
void initUniforms() {
    myBasicShader.useShaderProgram();

    model = glm::mat4(1.0f);
    modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model");

    view = myCamera.getViewMatrix();
    viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
    normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");

    // ------------ explicare adaugare -----------
    // planul indepartat (far) este setat la 200.0f pentru a cuprinde muntii si decorul din fundal
    projection = glm::perspective(
        glm::radians(45.0f),
        (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
        0.1f,
        200.0f
    );
    // ------------ explicare adaugare -----------
    projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    // ------------ explicare adaugare -----------
    // configureaza directia si culoarea calda a luminii pentru efectul de apus
    lightDir = glm::normalize(glm::vec3(-0.6f, 0.22f, -0.75f));
    lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
    glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

    lightColor = glm::vec3(1.0f, 0.62f, 0.35f);
    lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));
    // ------------ explicare adaugare -----------
}

// ------------ explicare adaugare -----------
// functie ajutatoare care trimite matricile pentru un anumit obiect si il deseneaza
void renderObject(gps::Model3D& obj, const glm::mat4& objModel, gps::Shader& shader) {
    shader.useShaderProgram();
    glm::mat4 currentView = myCamera.getViewMatrix();
    glm::mat3 currentNormalMat = glm::mat3(glm::inverseTranspose(currentView * objModel));

    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(currentView));
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(objModel));
    glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(currentNormalMat));

    obj.Draw(shader);
}
// ------------ explicare adaugare -----------

// deseneaza intreaga scena cadru cu cadru
void renderScene() {
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 1. obiecte opace
    renderObject(sceneBase, model, myBasicShader);

    // ------------ explicare adaugare -----------
    // exemplu de randare pentru obiect animat si pentru obiecte transparente la finalul cadrului
    // glm::mat4 spinnerModel = glm::rotate(model, glm::radians(spinnerAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    // renderObject(spinner, spinnerModel, myBasicShader);

    // 2. obiecte transparente (la final, cu blending activat si depthMask dezactivat pe durata lor)
    // glEnable(GL_BLEND);
    // glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    // glDepthMask(GL_FALSE);
    // renderObject(windowGlass, model, myBasicShader);
    // glDepthMask(GL_TRUE);
    // glDisable(GL_BLEND);
    // ------------ explicare adaugare -----------
}

// elibereaza resursele ferestrei la inchiderea aplicatiei
void cleanup() {
    myWindow.Delete();
}

// punctul de intrare in aplicatie
int main(int argc, const char* argv[]) {
    try {
        initOpenGLWindow();
    }
    catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    initOpenGLState();
    initModels();
    initShaders();
    initUniforms();
    setWindowCallbacks();

    glCheckError();

    // bucla principala de randare
    while (!glfwWindowShouldClose(myWindow.getWindow())) {
        processMovement();
        renderScene();

        glfwPollEvents();
        glfwSwapBuffers(myWindow.getWindow());

        glCheckError();
    }

    cleanup();
    return EXIT_SUCCESS;
}