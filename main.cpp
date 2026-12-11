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
#include <cmath> // --modificare pas 1--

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

// --modificare pas 1-- (variabile pentru a doua sursa de lumina, ceata, fallback texturi, moduri, animatie si coliziuni)
float sceneAngleY = 0.0f;
float sceneScale = 1.0f;
float spinnerAngle = 0.0f;
float tourTime = 0.0f;
bool autoTour = false;
bool nightMode = false;
// --modificare pas 1-- (porneste/opreste rotirea anemometrului pe tasta V)
bool spinnerSpinning = false;

glm::vec3 targetCenter = glm::vec3(0.0f, 1.5f, 0.0f);
float targetRadius = 2.0f;
float cameraRadius = 0.6f;

GLint lightIntensityLoc;
GLint pointLightPosLoc;
GLint pointLightColorLoc;
GLint pointLightIntensityLoc;
GLint useDiffuseTexLoc;
GLint useSpecularTexLoc;
GLint fallbackColorLoc;
GLint alphaValueLoc;
GLint fogColorLoc;
GLint fogDensityLoc;

float lightIntensity = 1.0f;
glm::vec3 pointLightPos = glm::vec3(0.0f, 2.2f, 2.0f);
glm::vec3 pointLightColor = glm::vec3(1.0f, 0.72f, 0.30f);
float pointLightIntensity = 1.2f;
glm::vec3 fogColor = glm::vec3(0.82f, 0.48f, 0.38f);
float fogDensity = 0.025f;

glm::vec3 initialCamPos = glm::vec3(0.0f, 2.0f, 8.0f);
glm::vec3 initialCamTarget = glm::vec3(0.0f, 1.5f, 0.0f);
// --modificare pas 1--

// camera din scena
gps::Camera myCamera(
    initialCamPos, // --modificare pas 1--
    initialCamTarget, // --modificare pas 1--
    glm::vec3(0.0f, 1.0f, 0.0f)
);

GLfloat cameraSpeed = 0.12f; // --modificare pas 1--
GLboolean pressedKeys[1024];

// variabile pentru urmarirea mouse-ului si calculul unghiurilor de rotatie ale camerei
bool firstMouse = true;
double lastX = 512.0;
double lastY = 384.0;
float yaw = -90.0f;
float pitch = 0.0f;

// modelele 3d si variabilele pentru animatie
gps::Model3D sceneBase;
gps::Model3D spinner;
gps::Model3D windowGlass;

// shaderul principal
gps::Shader myBasicShader;

// verifica erorile openGL si le afiseaza in consola
GLenum glCheckError_(const char* file, int line)
{
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR)
    {
        std::string error;
        switch (errorCode)
        {
        case GL_INVALID_ENUM:
            error = "INVALID_ENUM";
            break;
        case GL_INVALID_VALUE:
            error = "INVALID_VALUE";
            break;
        case GL_INVALID_OPERATION:
            error = "INVALID_OPERATION";
            break;
        case GL_OUT_OF_MEMORY:
            error = "OUT_OF_MEMORY";
            break;
        case GL_INVALID_FRAMEBUFFER_OPERATION:
            error = "INVALID_FRAMEBUFFER_OPERATION";
            break;
        }
        std::cout << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

// --modificare pas 1-- (functii ajutatoare pentru mod noapte/apus si matricea model)
void applyLightingMode()
{
    if (nightMode)
    {
        lightIntensity = 0.25f;
        pointLightIntensity = 3.2f;
        fogColor = glm::vec3(0.10f, 0.10f, 0.18f);
        glClearColor(0.08f, 0.08f, 0.15f, 1.0f);
    }
    else
    {
        lightIntensity = 1.0f;
        pointLightIntensity = 1.2f;
        fogColor = glm::vec3(0.82f, 0.48f, 0.38f);
        glClearColor(0.85f, 0.42f, 0.25f, 1.0f);
    }

    myBasicShader.useShaderProgram();
    glUniform1f(lightIntensityLoc, lightIntensity);
    glUniform1f(pointLightIntensityLoc, pointLightIntensity);
    glUniform3fv(fogColorLoc, 1, glm::value_ptr(fogColor));
}

glm::mat4 buildSceneModelMatrix()
{
    glm::mat4 m(1.0f);
    m = glm::rotate(m, glm::radians(sceneAngleY), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::scale(m, glm::vec3(sceneScale));
    return m;
}
// --modificare pas 1--

// actualizeaza matricea view in shader si recalculeaza normalMatrix
void updateViewAndNormal(const glm::mat4& objModel)
{
    view = myCamera.getViewMatrix();
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    normalMatrix = glm::mat3(glm::inverseTranspose(view * objModel));
}

// callback la redimensionarea ferestrei: actualizeaza viewport-ul si matricea de proiectie
void windowResizeCallback(GLFWwindow* window, int width, int height)
{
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

// callback pentru tastele apasate sau eliberate
void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode)
{
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

    if (key >= 0 && key < 1024)
    {
        if (action == GLFW_PRESS)
        {
            pressedKeys[key] = true;

            // --modificare pas 1-- (1/2/3 moduri vizualizare, N mod noapte, P tur camera, R reset)
            if (key == GLFW_KEY_1)
            {
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            }
            if (key == GLFW_KEY_2)
            {
                glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            }
            if (key == GLFW_KEY_3)
            {
                glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
            }
            if (key == GLFW_KEY_N)
            {
                nightMode = !nightMode;
                applyLightingMode();
            }
            if (key == GLFW_KEY_P)
            {
                autoTour = !autoTour;
            }
            if (key == GLFW_KEY_R)
            {
                autoTour = false;
                sceneAngleY = 0.0f;
                sceneScale = 1.0f;
                yaw = -90.0f;
                pitch = 0.0f;
                myCamera = gps::Camera(initialCamPos, initialCamTarget, glm::vec3(0.0f, 1.0f, 0.0f));
                model = buildSceneModelMatrix();
            }
            if (key == GLFW_KEY_V)
            {
                spinnerSpinning = !spinnerSpinning;
            }
            // --modificare pas 1--
        }
        else if (action == GLFW_RELEASE)
        {
            pressedKeys[key] = false;
        }
    }
}

// callback pentru miscarea mouse-ului: roteste camera cat timp butonul stang este tinut apasat
void mouseCallback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = static_cast<float>(xpos - lastX);
    float yoffset = static_cast<float>(lastY - ypos);
    lastX = xpos;
    lastY = ypos;

    if (!autoTour && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)   // --modificare pas 1--
    {
        const float sensitivity = 0.1f;
        yaw += xoffset * sensitivity;
        pitch += yoffset * sensitivity;

        if (pitch > 89.0f) pitch = 89.0f;
        if (pitch < -89.0f) pitch = -89.0f;

        myCamera.rotate(pitch, yaw);
        updateViewAndNormal(model);
    }
}

// proceseaza deplasarea camerei, rotatia obiectului principal si animatia continua
void processMovement()
{
    bool moved = false;

    // --modificare pas 1-- (animatie automata de prezentare a camerei pe tasta P)
    if (autoTour)
    {
        tourTime += 0.01f;
        float radius = 9.0f;
        glm::vec3 tourPos(
            sin(tourTime) * radius,
            3.2f + sin(tourTime * 0.7f) * 0.6f,
            cos(tourTime) * radius
        );
        myCamera = gps::Camera(tourPos, targetCenter, glm::vec3(0.0f, 1.0f, 0.0f));
        moved = true;
    }
    else
    {
        // --modificare pas 1--
        if (pressedKeys[GLFW_KEY_W])
        {
            myCamera.move(gps::MOVE_FORWARD, cameraSpeed);
            moved = true;
        }
        if (pressedKeys[GLFW_KEY_S])
        {
            myCamera.move(gps::MOVE_BACKWARD, cameraSpeed);
            moved = true;
        }
        if (pressedKeys[GLFW_KEY_A])
        {
            myCamera.move(gps::MOVE_LEFT, cameraSpeed);
            moved = true;
        }
        if (pressedKeys[GLFW_KEY_D])
        {
            myCamera.move(gps::MOVE_RIGHT, cameraSpeed);
            moved = true;
        }
    } // --modificare pas 1--

    if (pressedKeys[GLFW_KEY_Q])
    {
        sceneAngleY -= 1.0f; // --modificare pas 1--
        model = buildSceneModelMatrix(); // --modificare pas 1--
        moved = true;
    }
    if (pressedKeys[GLFW_KEY_E])
    {
        sceneAngleY += 1.0f; // --modificare pas 1--
        model = buildSceneModelMatrix(); // --modificare pas 1--
        moved = true;
    }

    // --modificare pas 1-- (scalare din tastele + / -)
    if (pressedKeys[GLFW_KEY_EQUAL] || pressedKeys[GLFW_KEY_KP_ADD])
    {
        sceneScale += 0.01f;
        model = buildSceneModelMatrix();
        moved = true;
    }
    if (pressedKeys[GLFW_KEY_MINUS] || pressedKeys[GLFW_KEY_KP_SUBTRACT])
    {
        sceneScale -= 0.01f;
        if (sceneScale < 0.2f) sceneScale = 0.2f;
        model = buildSceneModelMatrix();
        moved = true;
    }
    // --modificare pas 1--

    // --modificare pas 1-- (coliziune simpla fara acces direct la membrii private din Camera)
    glm::vec3 currentCamPos = glm::vec3(glm::inverse(myCamera.getViewMatrix())[3]);
    float distToTarget = glm::length(currentCamPos - targetCenter);
    if (distToTarget < (cameraRadius + targetRadius))
    {
        glm::vec3 pushDir = (distToTarget > 0.0001f)
            ? glm::normalize(currentCamPos - targetCenter)
            : glm::vec3(0.0f, 0.0f, 1.0f);
        glm::vec3 newPos = targetCenter + pushDir * (cameraRadius + targetRadius);
        glm::vec3 offset = newPos - currentCamPos;
        // deplaseaza camera inapoi de-a lungul directiei de respingere
        if (glm::length(offset) > 0.0001f)
        {
            myCamera.move(gps::MOVE_BACKWARD, glm::length(offset));
        }
        moved = true;
    }
    // --modificare pas 1--

    if (moved)
    {
        updateViewAndNormal(model);

    }

    // incrementeaza continuu unghiul pentru animatia obiectului mobil
    if (spinnerSpinning)
    {
        spinnerAngle += 1.2f;
        if (spinnerAngle >= 360.0f) spinnerAngle -= 360.0f;
    }
}

// creeaza fereastra openGL
void initOpenGLWindow()
{
    myWindow.Create(1024, 768, "OpenGL Mountain Sunset");
}

// inregistreaza functiile callback pentru fereastra, tastatura si mouse
void setWindowCallbacks()
{
    glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
}

// initializeaza starile openGL (culoare fundal, depth test, face culling, srgb)
void initOpenGLState()
{
    glClearColor(0.85f, 0.42f, 0.25f, 1.0f);
    glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
    glEnable(GL_FRAMEBUFFER_SRGB);
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);
    glPointSize(3.0f); // --modificare pas 1--
}

// incarca modelele 3d din fisierele .obj
void initModels()
{
    sceneBase.LoadModel("models/scene_base/scene-base.obj");
    spinner.LoadModel("models/anemometer_spinner/anemometer_spinner.obj");
    windowGlass.LoadModel("models/window_glass/window_glass.obj");
}

// incarca si compileaza vertex si fragment shader-ul
void initShaders()
{
    myBasicShader.loadShader(
        "shaders/basic.vert",
        "shaders/basic.frag"
    );
}

// initializeaza matricile si uniformele de iluminare in shader
void initUniforms()
{
    myBasicShader.useShaderProgram();

    model = buildSceneModelMatrix(); // --modificare pas 1--
    modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model");

    view = myCamera.getViewMatrix();
    viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
    normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");

    projection = glm::perspective(
        glm::radians(45.0f),
        (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
        0.1f,
        200.0f
    );
    projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    // configureaza directia si culoarea calda a luminii pentru efectul de apus
    lightDir = glm::normalize(glm::vec3(-0.6f, 0.22f, -0.75f));
    lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
    glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

    lightColor = glm::vec3(1.0f, 0.62f, 0.35f);
    lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    // --modificare pas 1-- (uniforme pentru lumina 2, fallback texturi si ceata)
    lightIntensityLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightIntensity");
    pointLightPosLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPos");
    pointLightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightColor");
    pointLightIntensityLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightIntensity");
    useDiffuseTexLoc = glGetUniformLocation(myBasicShader.shaderProgram, "useDiffuseTex");
    useSpecularTexLoc = glGetUniformLocation(myBasicShader.shaderProgram, "useSpecularTex");
    fallbackColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "fallbackColor");
    alphaValueLoc = glGetUniformLocation(myBasicShader.shaderProgram, "alphaValue");
    fogColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "fogColor");
    fogDensityLoc = glGetUniformLocation(myBasicShader.shaderProgram, "fogDensity");

    glUniform1f(lightIntensityLoc, lightIntensity);
    glUniform3fv(pointLightPosLoc, 1, glm::value_ptr(pointLightPos));
    glUniform3fv(pointLightColorLoc, 1, glm::value_ptr(pointLightColor));
    glUniform1f(pointLightIntensityLoc, pointLightIntensity);
    glUniform3fv(fogColorLoc, 1, glm::value_ptr(fogColor));
    glUniform1f(fogDensityLoc, fogDensity);
    // --modificare pas 1--
}

// functie ajutatoare care trimite matricile pentru un anumit obiect si il deseneaza
void renderObject(
    gps::Model3D& obj,
    const glm::mat4& objModel,
    gps::Shader& shader,
    bool useDiffuseTex, // --modificare pas 1--
    bool useSpecularTex, // --modificare pas 1--
    const glm::vec3& fallbackColor, // --modificare pas 1--
    float alphaValue // --modificare pas 1--
)
{
    shader.useShaderProgram();
    glm::mat4 currentView = myCamera.getViewMatrix();
    glm::mat3 currentNormalMat = glm::mat3(glm::inverseTranspose(currentView * objModel));

    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(currentView));
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(objModel));
    glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(currentNormalMat));

    // --modificare pas 1-- (trimite parametrii de textura/culoare/transparenta la fiecare desenare)
    glUniform1i(useDiffuseTexLoc, useDiffuseTex ? 1 : 0);
    glUniform1i(useSpecularTexLoc, useSpecularTex ? 1 : 0);
    glUniform3fv(fallbackColorLoc, 1, glm::value_ptr(fallbackColor));
    glUniform1f(alphaValueLoc, alphaValue);
    // --modificare pas 1--

    obj.Draw(shader);
}

// deseneaza intreaga scena cadru cu cadru
void renderScene()
{
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    // 1. obiecte opace
    renderObject(spinner, model, myBasicShader, false, false, glm::vec3(0.55f, 0.42f, 0.35f), 1.0f);

    // --modificare pas 1-- (rotatie in jurul axului propriu al anemometrului)
    //glm::vec3 spinnerPivot = glm::vec3(-1.8f, 2.5f, 1.2f); // inlocuieste cu pozitia reala din Blender
    //glm::mat4 spinnerModel = glm::translate(model, spinnerPivot);
    //spinnerModel = glm::rotate(spinnerModel, glm::radians(spinnerAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    //spinnerModel = glm::translate(spinnerModel, -spinnerPivot);
    //renderObject(spinner, spinnerModel, myBasicShader, false, false, glm::vec3(0.75f, 0.72f, 0.68f), 1.0f);

    glm::vec3 spinnerPivot = glm::vec3(0.0f, 0.0f, 0.0f); // il ajustam daca nu e in origine
    glm::mat4 spinnerModel = glm::translate(model, spinnerPivot);
    spinnerModel = glm::rotate(spinnerModel, glm::radians(spinnerAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    spinnerModel = glm::translate(spinnerModel, -spinnerPivot);
    renderObject(sceneBase, spinnerModel, myBasicShader, false, false, glm::vec3(0.75f, 0.72f, 0.68f), 1.0f);

    // 2. obiecte transparente la final (geamul cabanei)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glDepthMask(GL_FALSE);
    renderObject(windowGlass, model, myBasicShader, false, false, glm::vec3(1.0f, 0.80f, 0.45f), 0.45f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
}

// elibereaza resursele ferestrei la inchiderea aplicatiei
void cleanup()
{
    myWindow.Delete();
}

// punctul de intrare in aplicatie
int main(int argc, const char* argv[])
{
    try
    {
        initOpenGLWindow();
    }
    catch (const std::exception& e)
    {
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
    while (!glfwWindowShouldClose(myWindow.getWindow()))
    {
        processMovement();
        renderScene();

        glfwPollEvents();
        glfwSwapBuffers(myWindow.getWindow());

        glCheckError();
    }

    cleanup();
    return EXIT_SUCCESS;
}
