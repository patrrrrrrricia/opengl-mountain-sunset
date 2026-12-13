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

//pt skybox
#include "SkyBox.hpp"
#include <vector>

#include <iostream>
#include <cmath> 

//------------------------------------------------------------MAIN----------------------------------------------------------------

//fereastra aplicatiei
gps::Window myWindow;

//verifica erorile opengl si le afiseaza in consola
//cand o comanda grafica nu se poate executa
GLenum glCheckError_(const char* file, int line)
{
    //ultimul cod de eroare de citit din stiva de erori OpenGL
    GLenum errorCode;
    //parcurge toate erorile acumulate pana cand nu mai exista erori
    while ((errorCode = glGetError()) != GL_NO_ERROR)
    {
        std::string error;
        switch (errorCode)
        {
            //param invalid
        case GL_INVALID_ENUM:
            error = "INVALID_ENUM";
            break;
            //val numerica inafara interval permis
        case GL_INVALID_VALUE:
            error = "INVALID_VALUE";
            break;
            //operatie interzisa in starea curenta
        case GL_INVALID_OPERATION:
            error = "INVALID_OPERATION";
            break;
            //memorie insuficienta pt a executa comanda
        case GL_OUT_OF_MEMORY:
            error = "OUT_OF_MEMORY";
            break;
            //framebuffer ul activ e incomplet/invalid pt operatia ceruta
        case GL_INVALID_FRAMEBUFFER_OPERATION:
            error = "INVALID_FRAMEBUFFER_OPERATION";
            break;
        }
        std::cout << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return errorCode;
}
//completeaza automat numele fisierului si nr liniei la apelul glCheckError() 
#define glCheckError() glCheckError_(__FILE__, __LINE__)

//programul shader principal folosit la randarea scenei
gps::Shader myBasicShader;

//--- PAS 1 --- a) starea scenei, a iluminarii si functii ajutatoare ------------------------------------------

//locatiile uniformelor din shader pentru lumini si ceata
//tip de date din OpenGL(echiv. 32 biti - int)
GLint lightIntensityLoc;
GLint pointLightIntensityLoc;
GLint fogColorLoc;

//starea MOD ZI VS MOD NOAPTE si valorile asociate
bool nightMode = false;
float lightIntensity = 1.0f;
float pointLightIntensity = 1.2f;
glm::vec3 fogColor = glm::vec3(0.82f, 0.48f, 0.38f);

//fucntia care comuta intre iluminarea de apus si modul de noapte(si modul de zi)
void applyLightingMode()
{
    //activ pe mod noapte(tasta N)
    if (nightMode)
    {
        //scade intensitatea luminii principale(directionale) pentru a crea intuneric
        lightIntensity = 0.25f;
        //creste intensitatea luminii punctiforme ca sa lumineze mai vizibil pe intuneric
        pointLightIntensity = 3.2f;
        //seteaza o culoare inchisa albastru-violet pentru ceata din shader
        fogColor = glm::vec3(0.10f, 0.10f, 0.18f);
        //pregateste culoarea albastru-inchis de fundal pentru urmatorul glClear din renderScene()
        glClearColor(0.08f, 0.08f, 0.15f, 1.0f);
    }
    //caz contrar, mod zi
    else
    {
        //revine la intensitatea normala a luminii directionale de apus
        lightIntensity = 1.0f;
        //reduce lumina punctiforma la o valoare mai discreta in lumina zilei/apusului
        pointLightIntensity = 1.2f;
        //seteaza culoarea calda a cetii potrivita pentru apus
        fogColor = glm::vec3(0.82f, 0.48f, 0.38f);
        //pregateste culoarea calda portocaliu-roscat de fundal pentru urmatorul glClear
        glClearColor(0.85f, 0.42f, 0.25f, 1.0f);
    }

    //apelurile pt a trimite pe placa video GPU noile valori ale luminii/cetei pt mod zi/noapte
    //activeaza programul shader principal inainte de a-i trimite variabilele uniform
    myBasicShader.useShaderProgram();

    //trimite in shader noua intensitate a luminii principale
    glUniform1f(lightIntensityLoc, lightIntensity);

    //trimite in shader noua intensitate a luminii punctiforme(3.2f noapte vs 1.2f apus)
    glUniform1f(pointLightIntensityLoc, pointLightIntensity);

    //trimite in shader noul vector RGB al culorii cetii (convertit la pointer float prin glm::value_ptr)
    glUniform3fv(fogColorLoc, 1, glm::value_ptr(fogColor));
}

//unghiul de rotatie pe y si factorul de scalare al scenei
float sceneAngleY = 0.0f; //tastele Q si E
float sceneScale = 1.0f; //+ si -, cu R resetare

//construieste matricea de transformare pentru scena (rotatie y si scalare)
glm::mat4 buildSceneModelMatrix()
{
    //init matrice de 4x4(fara rotatie, translatie sau scalare)
    glm::mat4 m(1.0f);
    //aplica rotatia scenei in jurul axei verticale y (unghiul este convertit din grade in radiani)
    m = glm::rotate(m, glm::radians(sceneAngleY), glm::vec3(0.0f, 1.0f, 0.0f));
    //aplica scalarea uniforma a scenei pe toate axele (x, y, z) cu factorul sceneScale
    m = glm::scale(m, glm::vec3(sceneScale));
    //matricea model finala pentru a fi folosita la randarea obiectelor din scena
    return m;
}

//pozitia initiala a camerei si punctul spre care priveste
glm::vec3 initialCamPos = glm::vec3(0.0f, 2.0f, 8.0f);
glm::vec3 initialCamTarget = glm::vec3(0.0f, 1.5f, 0.0f);

//camera din scena
gps::Camera myCamera(
    initialCamPos,  //poz camera
    initialCamTarget, //punctul spre care priveste camera
    glm::vec3(0.0f, 1.0f, 0.0f) //vectorul UP(Axa Y poz indica directia in sus)
);

//locatia(index) view in shader pt ViewMatrix a camerei
GLint viewLoc;

//actualizeaza matricea view in shader
void updateViewMatrix()
{
    //calculeaza ViewMatrix in funct de poz si orientarea curenta a camerei
    glm::mat4 view = myCamera.getViewMatrix();

    //activare program shader
    myBasicShader.useShaderProgram();

    //trimitere matrice 4x4 view in shader la loc viewLoc
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
}

//locatia(index) de proiectie in shader
GLint projectionLoc;

//callback la redimensionarea ferestrei: actualizeaza viewport-ul si matricea de proiectie
void windowResizeCallback(GLFWwindow* window, int width, int height)
{
    //evita impartirea la zero la calculul raportului de aspect daca fereastra este minimizata
    if (height == 0) height = 1;

    //salveaza noile dimensiuni ale ferestrei in obiectul myWindow
    myWindow.setWindowDimensions({ width, height });

    //seteaza zona de randare OpenGL pe intreaga suprafata noua a ferestrei
    glViewport(0, 0, width, height);

    //recalculeaza matricea de proiectie perspectiva cu noul raport latime/inaltime 
    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),  //unghi de 45 pe verticala
        (float)width / (float)height, //obiectele sa nu se alungeasca la schimbarea formei ferestrei
        0.1f,   //limita min
        200.0f  //lim maxima pt randare obiecte
    );

    //activare program shader 
    myBasicShader.useShaderProgram();

    //trimite noua matrice de proiectie
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
}


//--- PAS 1 --- b) controale din tastatura si mouse --------------------------------------------------------

//retine starea fiecarei taste(apasata sau eliberata)
GLboolean pressedKeys[1024];

//variabile pentru controlul turului camerei, resetarii si rotatiei anemometrului
bool autoTour = false;
float yaw = -90.0f;  //rot stanga/dreapta(-90)
float pitch = 0.0f; //rot sus/jos
//porneste/preste rotirea anemometrului pe tasta V
bool spinnerSpinning = false;

//callback pentru tastele apasate sau GLberate
//GLFW-bibl. pt a crea fereastra si sa gestioneze intr. la utilizator(taste/mouse)
void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode)
{
    //close window pe ESC
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

    //codul tastei valid in interv tablou pressedKeys
    if (key >= 0 && key < 1024)
    {
        //tasta apasata
        if (action == GLFW_PRESS)
        {
            //marchez tasta fiind apasata(pt miscari continue WASD)
            pressedKeys[key] = true;

            //1/2/3 moduri vizualizare, N mod noapte, P tur camera, R reset, V animatie
            //TASTA 1
            if (key == GLFW_KEY_1)
            {
                //randare normala
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            }
            //TASTA 2
            if (key == GLFW_KEY_2)
            {
                //randare wireframe(doar muchii)
                glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            }
            //TASTA 3
            if (key == GLFW_KEY_3)
            {
                //randare doar cu puncte pe varfuri
                glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
            }
            //TASTA N
            if (key == GLFW_KEY_N)
            {
                //schimba intre modul zi/apus si modul noapte
                //comuta/inverseaza valoarea booleana 
                nightMode = !nightMode;
                //aplica modif de iluminare in shader
                applyLightingMode();
            }
            //TASTA P
            if (key == GLFW_KEY_P)
            {
                //porneste sau opreste turul automat al camerei
                autoTour = !autoTour;
            }
            //TASTA R
            if (key == GLFW_KEY_R)
            {
                //reseteaza camera, rotatia, scala si modul de tur
                autoTour = false;  //oprire tur atomat camera
                sceneAngleY = 0.0f; //rot scene in jur axa verticala
                sceneScale = 1.0f;  //reseteaza scalarea intregii scene
                yaw = -90.0f;       //reset unghi rotatie(stanga/dreapta) al camerei
                pitch = 0.0f;       //reset unghi rotatie(sus/jos)

                //recinstruieste camera la poz si tinta initiala
                myCamera = gps::Camera(initialCamPos, initialCamTarget, glm::vec3(0.0f, 1.0f, 0.0f));

                //ViewMatrix resetata catre shader
                updateViewMatrix();
            }
            //TASTA V
            if (key == GLFW_KEY_V)
            {
                //porneste/opreste rotirea anemometrului
                spinnerSpinning = !spinnerSpinning;
            }
        }
        //tasta a fost eliberata
        else if (action == GLFW_RELEASE)
        {
            //marcare tasta ca neapasata
            pressedKeys[key] = false;
        }
    }
}

//variabile pentru urmarirea mouse-ului la rotirea camerei
//previne salt brusc al camerei la prima miscare a mouse-ului
bool firstMouse = true;
//ultim poz pe axa X a cursorului(centrul latime de 1024 px)
double lastX = 512.0;
//ultima poz pe axa Y a cursorului(centrul inaltime de 768 px)
double lastY = 384.0;

//callback pentru miscarea mouse-ului: roteste camera cat timp butonul stang este tinut apasat
void mouseCallback(GLFWwindow* window, double xpos, double ypos)
{
    //la prima miscare cursor
    //sincronizare poz anterioara ca sa evite un salt brusc al camerei
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    //calculeaza deplasarea mouse-ului fata de cadrul anterior
    float xoffset = static_cast<float>(xpos - lastX);

    //scade ypos din lastY deoarece pe ecran y creste in jos
    //iar in OpenGL privirea in sus inseamna pitch mai mare
    float yoffset = static_cast<float>(lastY - ypos);

    //salveaza pozitia curenta a cursorului pentru urmatoarea miscare
    lastX = xpos;
    lastY = ypos;

    //rot camera cand turul automat este oprit si butonul stang al mouse-ului este tinut apasat
    if (!autoTour && glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS)  
    {
        //factor de sensibilitate pentru a face rotatia 
        const float sensitivity = 0.1f;

        //actualizeaza unghiul orizontal (stanga/dreapta) si pe cel vertical (sus/jos)
        yaw += xoffset * sensitivity;
        pitch += yoffset * sensitivity;

        //limiteaza pitch-ul ca sa nu se dea camera peste cap
        if (pitch > 89.0f) pitch = 89.0f;
        if (pitch < -89.0f) pitch = -89.0f;

        //recalculeaza directia de privire a camerei pe baza noilor unghiuri
        myCamera.rotate(pitch, yaw);

        //trimite noua matrice view actualizata catre shader
        updateViewMatrix();
    }
}

//--- PAS 1 --- c) miscare, coliziuni si actualizarea animatiei --------------------------------------------

//parametri pentru turul automat, deplasarea camerei, coliziuni si rotatia anemometrului
//timpul acumulat in timpul turului automat al camerei(folosit pentru a calcula traiectoria)
float tourTime = 0.0f;

//punctul central (X, Y, Z) tinta din jurul sau spre care se orienteaza/deplaseaza camera
glm::vec3 targetCenter = glm::vec3(0.0f, 1.5f, 0.0f);

GLfloat cameraSpeed = 0.12f; // viteza de deplasare a camerei

//raza zonei tinta/de protectie din jurul centrului scenei sau obiectului
float targetRadius = 2.0f;
//raza camerei tratata ca o sfera/cerc pentru verificarea coliziunilor cu obstacole sau limite
float cameraRadius = 0.6f;
//unghiul curent de rotatie (in grade sau radiani) al paletelor anemometrului
float spinnerAngle = 0.0f;

//proceseaza deplasarea camerei, transformarile scenei si animatia anemometrului
void processMovement()
{
    //indica daca pozitia camerei s-a schimbat in cadrul curent
    bool moved = false;

    //miscare circulara automata a camerei
    //este activ turul automat
    if (autoTour)
    {
        //avanseaza parametrul de timp al traiectoriei automate
        tourTime += 0.01f;
        //raza cercului pe care orbiteaza camera in jurul centrului
        float radius = 9.0f;
        //calculeaza pozitia 3D pe cerc cu o usoara oscilatie pe inaltime (axa Y)
        glm::vec3 tourPos(
            sin(tourTime) * radius,
            3.2f + sin(tourTime * 0.7f) * 0.6f,
            cos(tourTime) * radius
        );
        //orienteaza camera spre punctul central targetCenter cu susul pe +Y
        myCamera = gps::Camera(tourPos, targetCenter, glm::vec3(0.0f, 1.0f, 0.0f));
        //marcheaza ca matricea view trebuie trimisa catre shader
        moved = true;
    }
    //cand nu e activ, manual pe taste
    else
    {
        //deplasare manuala a camerei din tastele wasd
        //TASTA W
        if (pressedKeys[GLFW_KEY_W])
        {
            //deplaseaza camera inainte
            myCamera.move(gps::MOVE_FORWARD, cameraSpeed);
            moved = true;
        }
        //TASTA S
        if (pressedKeys[GLFW_KEY_S])
        {
            //deplaseaza camera inapoi
            myCamera.move(gps::MOVE_BACKWARD, cameraSpeed);
            moved = true;
        }
        //TASTA A
        if (pressedKeys[GLFW_KEY_A])
        {
            //deplaseaza camera la stanga
            myCamera.move(gps::MOVE_LEFT, cameraSpeed);
            moved = true;
        }
        //TASTA D
        if (pressedKeys[GLFW_KEY_D])
        {
            //deplaseaza camera la dreapta
            myCamera.move(gps::MOVE_RIGHT, cameraSpeed);
            moved = true;
        }
    } 

    //rotirea intregii scene pe axa y cu q si e
    //TASTA Q
    if (pressedKeys[GLFW_KEY_Q])
    {
        //roteste scena in sensul negativ al axei Y
        sceneAngleY -= 1.0f; 
    }
    //TASTA E
    if (pressedKeys[GLFW_KEY_E])
    {
        //roteste scena in sensul pozitiv al axei Y
        sceneAngleY += 1.0f; //--PAS 1--
    }

    //scalarea scenei din tastele + si -
    if (pressedKeys[GLFW_KEY_EQUAL] || pressedKeys[GLFW_KEY_KP_ADD])
    {
        //mareste scala intregii scene
        sceneScale += 0.01f;
    }
    if (pressedKeys[GLFW_KEY_MINUS] || pressedKeys[GLFW_KEY_KP_SUBTRACT])
    {
        //micsoreaza scala scenei si o pastreaza la minim 0.2f ca sa nu dispara sau sa se inverseze
        sceneScale -= 0.01f;
        if (sceneScale < 0.2f) sceneScale = 0.2f;
    }

    //impiedica apropierea camerei prea mult de centrul scenei
   
    //extrage pozitia curenta a camerei din coloana a patra a inversei matricei view
    glm::vec3 currentCamPos = glm::vec3(glm::inverse(myCamera.getViewMatrix())[3]);

    //calculeaza distanta dintre camera si centrul tinta
    float distToTarget = glm::length(currentCamPos - targetCenter);

    //verifica daca camera a intrat in zona minima permisa (suma razelor)
    if (distToTarget < (cameraRadius + targetRadius))
    {
        //alege directia de departare fata de centru; 
        //daca distanta e aproape zero, foloseste o directie implicita
        glm::vec3 pushDir;
        //verif daca exista o distanta suficient de mare fata de centru
        //pt a calcula o dir valida
        if (distToTarget > 0.0001f)
        {
            //calculeaza directia normalizata (lungime 1) de la tinta spre pozitia actuala a camerei
            pushDir = glm::normalize(currentCamPos - targetCenter);
        }
        else
        {
            //daca distanta e aproape zero, foloseste o directie implicita pe +Z 
            //ca sa evite impartirea la zero / NaN
            pushDir = glm::vec3(0.0f, 0.0f, 1.0f);
        }

        //calculeaza pozitia corecta la limita razei minime
        glm::vec3 newPos = targetCenter + pushDir * (cameraRadius + targetRadius);

        //calculeaza vectorul de corectie fata de pozitia actuala
        glm::vec3 offset = newPos - currentCamPos;

        //deplaseaza camera inapoi de-a lungul directiei de respingere
        if (glm::length(offset) > 0.0001f)
        {
            myCamera.move(gps::MOVE_BACKWARD, glm::length(offset));
        }
        moved = true;
    }

    //trimite matricea view actualizata in shader doar daca camera s-a miscat
    if (moved)
    {
        updateViewMatrix();
    }

    //actualizeaza unghiul de rotatie pentru animatia anemometrului cand este pornita
    if (spinnerSpinning)
    {
        //aduna unghiul de rotatie si il mentine in intervalul [0, 360)
        spinnerAngle += 1.2f;
        if (spinnerAngle >= 360.0f) spinnerAngle -= 360.0f;
    }
}

//creeaza fereastra openGL si initializeaza contextul
void initOpenGLWindow()
{
    //latime, inaltime fereastra + titlu
    myWindow.Create(1024, 768, "OpenGL Mountain Sunset - Patricia");
}

//inregistreaza functiile callback pentru fereastra, tastatura si mouse
void setWindowCallbacks()
{
    //apeleaza windowResizeCallback de fiecare data cand fereastra este redimensionata
    //adapteaza OpenGL la noile dimensiuni
    glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);

    //apeleaza keyboardCallback de fiecare data cand o tasta este apasata sau eliberata
    //o conecteaza la evenimentele de tastatura a ferestrei OpenGL
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);

    ////apeleaza mouseCallback de fiecare data cand cursorul mouse-ului se misca in fereastra
    //permite rotirea camerei din mouse
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
}

//initializeaza starile openGL(culoare fundal, depth test, face culling, srgb)
void initOpenGLState()
{
    //seteaza culoarea de fundal (portocaliu-roscat de apus, RGBA) folosita la curatarea ecranului
    glClearColor(0.85f, 0.42f, 0.25f, 1.0f);

    //defineste zona din fereastra (in pixeli) in care OpenGL deseneaza scena
    glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);

    //activeaza conversia automata sRGB la scrierea in framebuffer pentru culori mai naturale
    glEnable(GL_FRAMEBUFFER_SRGB);

    //activeaza testul de adancime (Z-buffer) 
    //ca obiectele din spate sa nu acopere obiectele din fata
    glEnable(GL_DEPTH_TEST);

    //accepta un fragment nou doar daca adancimea lui este mai mica decat cea deja salvata (mai aproape de camera)
    glDepthFunc(GL_LESS);

    //activeaza eliminarea fetelor nevizibile pentru a creste performanta
    glEnable(GL_CULL_FACE);

    //elimina fetele orientate cu spatele (back faces) fata de camera
    glCullFace(GL_BACK);

    //stabileste ca fetele orientate in sens trigonometric (counter-clockwise) sunt fetele din fata
    glFrontFace(GL_CCW);

    //seteaza dimensiunea punctelor la 3 pixeli cand randarea este in modul GL_POINT (tasta 3)
    glPointSize(3.0f); 
}

//modelele 3d incarcate din fisiere .obj
gps::Model3D sceneBase;
gps::Model3D spinner;
gps::Model3D windowGlass;

//incarca modelele 3d din fisierele .obj
void initModels()
{
    sceneBase.LoadModel("models/scene_base/scene-base.obj");
    spinner.LoadModel("models/anemometer_spinner/anemometer_spinner.obj");
}

//incarca si compileaza vertex si fragment shader-ul
void initShaders()
{
    myBasicShader.loadShader(
        "shaders/basic.vert",
        "shaders/basic.frag"
    );
}

//--- PAS 1 --- d) trimiterea uniformelor si desenarea cu pivot --------------------------------------------

//locatiile uniformelor din shader initializate in initUniforms
GLint modelLoc; //loc matrice model(poz, rot si scalare obj in 3D)
GLint normalMatrixLoc; //loc matrice normala(transf corect normalelel la rot/scalare pt iluminare)
GLint lightDirLoc; //locatia directiei luminii directionale(din ce parte vin razele)
GLint lightColorLoc; //loc culorii si intensitatii luminii directtionale
GLint pointLightPosLoc; //loc poz in lume a luminii punctiforme(pointLight)
GLint pointLightColorLoc; //loc culorii luminii punctiforme
GLint useDiffuseTexLoc; //spune daca se foloseste diffuse texture(culore de baza)
GLint useSpecularTexLoc; //daca se foloseste textura specular(reflexiile)
GLint fallbackColorLoc; //loc culoare rez -> cand lipseste sau nu  textura diffuse
GLint alphaValueLoc; //loc val alpha(grad de opacitate-transparenta)
GLint fogDensityLoc; //locatia densitatii cetii aplicate in functie de distanta fata de camera

//------------ valori implicite de iluminare si ceata
//valorile initiale pentru lumina punctiforma si densitatea cetii
glm::vec3 pointLightPos = glm::vec3(0.0f, 2.2f, 2.0f);  //coord pt sursa de lumina punctiforma
glm::vec3 pointLightColor = glm::vec3(1.0f, 0.72f, 0.30f); //culoare RGB a luminii punctiforme
float fogDensity = 0.025f;  //cat de deasa e ceata din scena


//activeaza programul shader  -> val initale pt matrice camera/proiectie, lum apus, lum punctiforma si ceata pt randare
void initUniforms()
{
    //activeaza programul de shader inainte de a cauta locatii si a trimite variabilele uniform
    //variab uniforme(param trimiti in shader pt ceata si lumina)
    myBasicShader.useShaderProgram();

    //loc pt matricea model(activ ulterior pt fiecare obiect)
    modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model");

    //calculeaza ViewMatrix pt camera -> ia loc si o trimite in shader
    glm::mat4 view = myCamera.getViewMatrix();
    viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    //loc pt matricea normala(transf normalelor)
    normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");

    //construieste matricea de proiectie perspectiva
    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
        0.1f,
        200.0f
    );

    //loc pt matricea projection -> trimite catre shader
    projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    //configureaza directia si culoarea calda a luminii pentru efectul de apus
    //normalizeaza vectorul de directie al luminii directionale
    glm::vec3 lightDir = glm::normalize(glm::vec3(-0.6f, 0.22f, -0.75f));
    lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
    glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

    //seteaza culoarea portocaliu-cald specifica apusului pentru lumina directionala
    glm::vec3 lightColor = glm::vec3(1.0f, 0.62f, 0.35f);
    lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
    glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    //------obtine locatiile  variab uniform si trimite valorile initiale
    //face leg dintre numele din GLSL(OpenGL Shading Language) si cod C++
    //scriu shaderele si ruleaza direct pe GPU(placa video) in OpenGL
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

    //trimite valorile initiale pentru intensitatile luminilor, lumina punctiforma si ceata
    //o val de tip float catre o variabila uniform de tip float din shader activ pe GPU
    //schimb setarile senei fara recompilare shadere din GPU
    glUniform1f(lightIntensityLoc, lightIntensity);
    glUniform3fv(pointLightPosLoc, 1, glm::value_ptr(pointLightPos));
    glUniform3fv(pointLightColorLoc, 1, glm::value_ptr(pointLightColor));
    glUniform1f(pointLightIntensityLoc, pointLightIntensity);
    glUniform3fv(fogColorLoc, 1, glm::value_ptr(fogColor));
    glUniform1f(fogDensityLoc, fogDensity);

}

//-----------------------------SKYBOX-----------------------------------
gps::SkyBox mySkyBox;
gps::Shader skyboxShader;

void initSkyBox()
{
    std::vector<const GLchar*> faces;
    faces.push_back("skybox/posx.png");
    faces.push_back("skybox/negx.png");
    faces.push_back("skybox/posy.png");
    faces.push_back("skybox/negy.png");
    faces.push_back("skybox/posz.png");
    faces.push_back("skybox/negz.png");

    mySkyBox.Load(faces);
    skyboxShader.loadShader("shaders/skybox.vert", "shaders/skybox.frag");
}

//trimite matricile si parametrii de desenare pentru un obiect 3D si il randeaza
//comunicarea dintre shadere(GPU) si codul C++(CPU)
//(Graphics Processing Unit, placa video)
//(Central Processing Unit, procesorul central)
void renderObject(
    gps::Model3D& obj,        //modelul 3d (mesh-urile) care urmeaza sa fie desenat
    const glm::mat4& objModel, //matricea model a obiectului (pozitie, rotatie, scalare in lume)
    gps::Shader& shader,       //shaderul folosit pentru randarea obiectului
    bool useDiffuseTex,       //indica daca se foloseste textura diffuse (culoarea de baza)
    bool useSpecularTex,      //indica daca se foloseste textura specular (reflexiile)
    const glm::vec3& fallbackColor,    //culoarea de rezerva cand nu se foloseste textura diffuse
    float alphaValue        //valoarea de transparenta/opacitate
)
{

    //activeaza shaderul pt a trimite variabilele uniform in program
    shader.useShaderProgram();

    //ia matricea view curenta a camerei si calculeaza matricea normala in spatiul camerei
    //pt ca iluminarea sa ramana corecta cand misc camera
    glm::mat4 currentView = myCamera.getViewMatrix();
    glm::mat3 currentNormalMat = glm::mat3(glm::inverseTranspose(currentView * objModel));

    //trimite in shader matricile view, model si normalMatrix
    //matrice 3x3 -> glUniformMatrix3fv
    //incarc noile valori din shader
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(currentView));
    glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(objModel));
    glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(currentNormalMat));

    //trimite parametrii de textura, culoare fallback si transparenta
    //daca obiectul foloseste textura diffuse, trimitem 1 in shader; altfel trimitem 0
    if (useDiffuseTex)
    {
        glUniform1i(useDiffuseTexLoc, 1);
    }
    else
    {
        glUniform1i(useDiffuseTexLoc, 0);
    }

    //daca obiectul foloseste textura specular (pentru reflexii), trimitem 1 in shader; altfel trimitem 0
    if (useSpecularTex)
    {
        glUniform1i(useSpecularTexLoc, 1);
    }
    else
    {
        glUniform1i(useSpecularTexLoc, 0);
    }

    //trimite culoarea de rezerva (vec3) folosita cand nu exista sau nu se aplica textura diffuse
    glUniform3fv(fallbackColorLoc, 1, glm::value_ptr(fallbackColor));

    //trimite valoarea de transparenta/opacitate (float) catre shader
    glUniform1f(alphaValueLoc, alphaValue);

    //trimite geometria modelului 3D catre GPU si declanseaza desenarea lui cu shaderul activ
    obj.Draw(shader);
}

//deseneaza intreaga scena cadru cu cadru (obiecte opace apoi obiecte transparente)
//pt un singur cadru(frame) - calc transf de baza a scenei
//deseneaza intai obiectele opace si la final obiectele transparente
void renderScene()
{
    //curata culoarea ecranului si buffer-ul de adancime inainte de noul cadru
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    //matricea de baza a scenei (rotatie y si scalare)
    glm::mat4 sceneModel = buildSceneModelMatrix();

    //1. obiecte opace
    //deseneaza baza scenei cu transformarea generala a scenei
    renderObject(sceneBase, sceneModel, myBasicShader, false, false, glm::vec3(0.75f, 0.72f, 0.68f), 1.0f);

    //calculeaza matricea pentru partea animata (rotor/anemometru) in jurul pivotului ales
    //defineste punctul pivot (axa/centrul de rotatie) in coordonatele scenei
    glm::vec3 spinnerPivot = glm::vec3(0.0f, 0.0f, 0.0f); //ajusteaza cu coordonatele pivotului din Blender

    //porneste de la transformarea generala a scenei si muta originea in punctul pivot
    glm::mat4 spinnerModel = glm::translate(sceneModel, spinnerPivot);
    //aplica rotatia cu unghiul spinnerAngle (convertit in radiani) in jurul axei verticale Y (0, 1, 0)
    spinnerModel = glm::rotate(spinnerModel, glm::radians(spinnerAngle), glm::vec3(0.0f, 1.0f, 0.0f));
    //readuce sistemul de coordonate inapoi de la pivot ca piesa sa ramana la locul ei in scena
    spinnerModel = glm::translate(spinnerModel, -spinnerPivot);

    //trimite in shader modelul spinner cu matricea rotita, fara texturi, culoare fallback si opacitate 1.0 (opac)
    renderObject(spinner, spinnerModel, myBasicShader, false, false, glm::vec3(0.55f, 0.42f, 0.35f), 1.0f);

    //2. obiecte transparente la final (geamul cabanei)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    //dezactiveaza scrierea in depth buffer pentru obiectele transparente ca sa nu blocheze ce e in spate
    glDepthMask(GL_FALSE);
    renderObject(windowGlass, sceneModel, myBasicShader, false, false, glm::vec3(1.0f, 0.80f, 0.45f), 0.45f);
    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);

    //-----------------------------SKYBOX-----------------------------------
    glm::mat4 currentView = myCamera.getViewMatrix();
    glm::mat4 currentProjection = glm::perspective(
        glm::radians(45.0f),
        (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
        0.1f,
        200.0f
    );
    mySkyBox.Draw(skyboxShader, currentView, currentProjection);
}

//elibereaza resursele ferestrei la inchiderea aplicatiei
void cleanup()
{
    //distruge fereastra si elibereaza resursele aferente ei
    myWindow.Delete();
}

//punctul de intrare in aplicatie
int main(int argc, const char* argv[])
{
    //incarca si initializeaza fereastra opengl, daca apare o eroare, afiseaza mesajul si iese
    try
    {
        initOpenGLWindow();
    }
    catch (const std::exception& e)
    {
        //arunca o eroare
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    //configureaza starile opengl(depth test, culoarea de fundal etc.)
    initOpenGLState();

    //incarca modelele 3D din fisiere
    initModels();

    //compileaza si leaga shaderele
    initShaders();

    //functia de initializare pt skybox
    initSkyBox();

    //obtine locatiile variabilelor unfirom din shader si seteaza valorile initiale
    initUniforms();

    //inregistreaza functiile callback pentru tastatura, mouse si redimensionarea ferestrei
    setWindowCallbacks();

    //verifica daca au aparut erori opengl in timpul fazei de initializare
    glCheckError();

    //bucla principala de randare (ruleaza cat timp fereastra nu trebuie inchisa)
    while (!glfwWindowShouldClose(myWindow.getWindow()))
    {
        //actualizeaza pozitia/orientarea camerei si animatiile pe baza input-ului si timpului
        processMovement();
        //deseneaza cadrul curent (obiecte opace apoi transparente)
        renderScene();

        //proceseaza evenimentele de sistem (taste apasate, miscare mouse, inchidere)
        glfwPollEvents();
        //schimba buffer-ul ascuns cu cel afisat pe ecran (double buffering)
        glfwSwapBuffers(myWindow.getWindow());

        //verifica eventualele erori opengl aparute in timpul cadrului curent
        glCheckError();
    }

    //elibereaza resursele ferestrei la inchiderea aplicatiei
    cleanup();
    //indica faptul ca aplicatia s-a incheiat cu succes
    return EXIT_SUCCESS;
}