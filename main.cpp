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

///-----------------------FUNCT VRIF EROARE OPENGL--------------------------------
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

///---------------------------------RESURSE GPU: SHADERE SI SHADOW MAP----------------
//ordinea de randare in cadru: shader umbre -> shader basic -> shader skybox -> FrameFinal(aplicatie)

//programul shader principal folosit la randarea scenei
gps::Shader myBasicShader;

//shader dedicat randarii hartii de adancime pentru shadow mapping (pass 1)
gps::Shader shadowShader;

//resursele opengl pentru shadow map (FBO, textura de adancime si rezolutia ei)
const unsigned int SHADOW_WIDTH = 2048;
const unsigned int SHADOW_HEIGHT = 2048;
GLuint depthMapFBO = 0;
GLuint depthMapTex = 0;

///--- PAS 1 --- a) starea scenei, a iluminarii si functii ajutatoare ------------------------------------------

///------------------SPECIFICARE SURSE DE LUMINA

///----------------------- UNIFORME SI MOD ZI/NOAPTE ---------------------------------
//locatiile uniformelor din shader pentru lumini si ceata
//tip de date din OpenGL(echiv. 32 biti - int)
GLint lightIntensityLoc;         //lumina directionala principala
GLint pointLightIntensityLoc;  //lumina punctiforma
GLint fogColorLoc;            //ceata

//starea MOD ZI VS MOD NOAPTE si valorile asociate (tonuri mai reci pentru aspect de iarna/blender)
bool nightMode = false;
float lightIntensity = 1.0f;
float pointLightIntensity = 1.2f;
glm::vec3 fogColor = glm::vec3(0.76f, 0.80f, 0.88f);

///-------------------------SHADOW MAPPING--------------------
//-----------------F.I 
//seteaza o foaie invizibila ca GPU sa stie cat de departe s obiecte de sursa de lumina
//initializeaza framebuffer-ul si textura de adancime pentru shadow mapping
void initShadowMap()
{
    //creeaza obiectul Framebuffer (FBO) in care vom randa scena din perspectiva luminii
    //fara sa desenam direct in fereastra vizibila utilizatorului
    glGenFramebuffers(1, &depthMapFBO);

    //genereaza ID-ul texturii care va stoca harta de adancime (distantele pana la obiecte)
    glGenTextures(1, &depthMapTex);

    //leaga textura pentru a-i configura dimensiunea, formatul si parametrii de filtrare
    glBindTexture(GL_TEXTURE_2D, depthMapTex);

    //aloca memoria texturii la rezolutia SHADOW_WIDTH x SHADOW_HEIGHT (2048x2048 pt umbre mai clare),
    //cu format GL_DEPTH_COMPONENT (doar adancime, nu culori RGB) si NULL (datele se scriu la randare)
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);

    //seteaza filtrare liniara la micsorare/marire pentru o interpolare mai lina a valorilor de adancime
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    //impiedica repetarea/intinderea texturii peste marginile shadow map-ului (coordonatele S si T)
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    //stabileste culoarea de bordura la 1.0f (adancime maxima), astfel incat zonele din afara
    //frustum-ului de umbra sa nu fie considerate automat in umbra
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    //activeaza framebuffer-ul dedicat umbrelor pentru a-i atasa textura de adancime
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);

    //leaga textura depthMapTex ca atasament de adancime (depth attachment) al FBO-ului
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTex, 0);

    //dezactiveaza scrierea si citirea culorilor, deoarece acest FBO este folosit doar pentru adancime
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    //verifica daca framebuffer-ul este complet si valid inainte de a fi folosit la randare
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
    {
        std::cerr << "ERROR: Shadow map Framebuffer is not complete!" << std::endl;
    }

    //revine la framebuffer-ul implicit (0 = fereastra principala) ca sa nu afecteze alte operatii
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

///-----------SHADOW MAPPING - MATRICE LIGHT SPACE(UMBRE) - pas 1 - textura adancime 2048x2048
//calculeaza matricea lightSpaceMatrix (proiectie ortografica * vedere) din directia luminii directionale
//orientare lumina directionala in spatiu(cea directionala nu are o poz anume fata de punctiforma)
//pt a sti unde cade umbra
glm::mat4 computeLightSpaceMatrix()
{
    //directia in care bate lumina directionala
    glm::vec3 lightDir = glm::normalize(glm::vec3(-0.6f, 0.22f, -0.75f))
        ;
    //pozitionam o "camera virtuala" a luminii in sens invers directiei de lumina (-lightDir),
    //la o distanta de 25 unitati fata de origine, ca sa cuprinda scena
    glm::vec3 lightPos = -lightDir * 25.0f;

    //!!!proiectie ortografica (raze paralele, specifica luminii directionale(cat de multa umbra am)
    //intre -18 si 18 pe X/Y si distantele near = 1.0f, far = 60.0f pe adancime
    //!!!!!!!!!!!!!pt suprafata mica
    glm::mat4 lightProj = glm::ortho(-18.0f, 18.0f, -18.0f, 18.0f, 1.0f, 60.0f);

    //ViewMatrix din punctul lightPos, orientata spre centrul scenei (0, 0, 0),
    //cu axa Y pozitiva (0, 1, 0) ca directie "sus"
    glm::mat4 lightView = glm::lookAt(lightPos, glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3(0.0f, 1.0f, 0.0f));
   
    //combina proiectia si vederea luminii
    return lightProj * lightView;
}

///-----------------FUNCTIE MOD ZI SI MOD NOAPTE----------------------------------------------
//fucntia care comuta intre iluminarea de apus si modul de noapte(si modul de zi)
//TASTA N
void applyLightingMode()
{
    //activ pe mod noapte(tasta N)
    if (nightMode)
    {
        //scade intensitatea luminii principale(directionale) pentru a crea intuneric
        lightIntensity = 0.25f;  //lumina noaptea
        //creste intensitatea luminii punctiforme ca sa lumineze mai vizibil pe intuneric
        pointLightIntensity = 3.2f;  //lumina noaptea
        //seteaza o culoare inchisa albastru-violet pentru ceata din shader
        fogColor = glm::vec3(0.10f, 0.10f, 0.18f);
        //pregateste culoarea albastru-inchis de fundal pentru urmatorul glClear din renderScene()
        glClearColor(0.08f, 0.08f, 0.15f, 1.0f);
    }
    //caz contrar, mod zi (tonuri reci/curate pentru zapada)
    else
    {
        //revine la intensitatea normala a luminii directionale
        lightIntensity = 1.0f;   //lumina ziua
        //reduce lumina punctiforma la o valoare mai discreta in lumina zilei
        pointLightIntensity = 1.2f;  //lum ziua
        //seteaza culoarea rece-gri albastruie a cetii potrivita pentru peisajul alb
        fogColor = glm::vec3(0.76f, 0.80f, 0.88f);
        //pregateste culoarea rece de fundal pentru urmatorul glClear
        glClearColor(0.72f, 0.76f, 0.84f, 1.0f);
    }

    //apelurile pt a trimite pe placa video GPU noile valori ale luminii/cetei pt mod zi/noapte
    //activeaza programul shader principal inainte de a-i trimite variabilele uniform
    myBasicShader.useShaderProgram();

    //trimite in shader noua intensitate a luminii principale
    if (lightIntensityLoc != -1) glUniform1f(lightIntensityLoc, lightIntensity);

    //trimite in shader noua intensitate a luminii punctiforme(3.2f noapte vs 1.2f zi)
    if (pointLightIntensityLoc != -1) glUniform1f(pointLightIntensityLoc, pointLightIntensity);

    //trimite in shader noul vector RGB al culorii cetii (convertit la pointer float prin glm::value_ptr)
    if (fogColorLoc != -1) glUniform3fv(fogColorLoc, 1, glm::value_ptr(fogColor));
}

///------------------------MATRICILE -> DE PE C++ PE GPU IN SHADERE--------------------------------------
// model -> view -> projection
// pregateste si camera si redimensionare fereastra
//transformarile de scalare si rotatie ale scenei pt a pastra proportiile la schimbarea feresttei
//updateViewMatric - transf world space in camera/ochiul spatiului(formula matricelor)
//World Space -> Camera Space.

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
    if (viewLoc != -1) glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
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
    if (projectionLoc != -1) glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
}


///--- PAS 1 --- b) controale din tastatura si mouse --------------------------------------------------------

//retine starea fiecarei taste(apasata sau eliberata)
GLboolean pressedKeys[1024];

//variabile pentru controlul turului camerei, resetarii si rotatiei anemometrului
bool autoTour = false;
float yaw = -90.0f;  //rot stanga/dreapta(-90)
float pitch = 0.0f; //rot sus/jos
//porneste/preste rotirea anemometrului pe tasta V
bool spinnerSpinning = false;

///---------------TASTATURA
//---------------VIZ SCENA: MISCAREA CAMEREI
//callback pentru tastele apasate sau eliberate
//GLFW-bibl. pt a crea fereastra si sa gestioneze intr. la utilizator(taste/mouse)
void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode)
{
    //close window pe ESC
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

    //codul tastei valid in interv tablou pressedKeys - tasta apasata
    if (key >= 0 && key < 1024)
    {
        //tasta apasata
        if (action == GLFW_PRESS)
        {
            //marchez tasta fiind apasata(pt miscari continue WASD)
            pressedKeys[key] = true;

            //1/2/3/4 moduri vizualizare, N mod noapte, P tur camera, R reset, V animatie
            //TASTA 1
            if (key == GLFW_KEY_1)
            {
                //seteaza modul de randare solid (umple interiorul triunghiurilor) pe ambele fete (fata si spate)
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            }
            //TASTA 2
            if (key == GLFW_KEY_2)
            {
                //seteaza modul wireframe (deseneaza doar muchiile poligoanelor, fara umplere)
                glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
            }
            //TASTA 3
            if (key == GLFW_KEY_3)
            {
                //seteaza modul poligonal pe puncte (deseneaza doar varfurile ca puncte, la dimensiunea setata cu glPointSize)
                glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
            }
            //TASTA 4
            if (key == GLFW_KEY_4)
            {
                //revine la randarea solida (GL_FILL), pastrand iluminarea neteda (smooth) calculata per fragment in shader
                glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
            }
            //TASTA N  ---------- MOD NOAPTE 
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

                //recinstruieste camera la poz si tinta initiala dupa resetare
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

///--------------------MOUSE
//variabile pentru urmarirea mouse-ului la rotirea camerei
//previne salt brusc al camerei la prima miscare a mouse-ului
bool firstMouse = true;
//ultim poz pe axa X a cursorului(centrul latime de 1024 px)
double lastX = 512.0;
//ultima poz pe axa Y a cursorului(centrul inaltime de 768 px)
double lastY = 384.0;

//callback pentru miscarea mouse-ului: roteste camera cat timp butonul stang este tinut apasat
//calc cursor cu pitch si yaw din camera(autoTour) nu e activ, limiteaza la 89 grade
void mouseCallback(GLFWwindow* window, double xpos, double ypos)
{
    //la prima miscare cursor
    //sincronizare poz anterioara ca sa evite un salt brusc al camerei
    if (firstMouse)
    {
        lastX = xpos;  //coord cursor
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

    //rot camera cand turul automat 
    if (!autoTour)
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

///--- PAS 1 --- c) miscare, coliziuni si actualizarea animatiei --------------------------------------------

//parametri pentru turul automat, deplasarea camerei, coliziuni si rotatia anemometrului
//timpul acumulat in timpul turului automat al camerei(folosit pentru a calcula traiectoria)
float tourTime = 0.0f;   //

//punctul central (X, Y, Z) tinta din jurul sau spre care se orienteaza/deplaseaza camera
glm::vec3 targetCenter = glm::vec3(0.0f, 1.5f, 0.0f);

GLfloat cameraSpeed = 0.12f; // viteza de deplasare a camerei

///------PARAM pt protectie/coliziune fata de centrul scene(FOTOREALISM...)
//raza zonei tinta/de protectie din jurul centrului scenei sau obiectului
float targetRadius = 2.0f;
//raza camerei tratata ca o sfera/cerc pentru verificarea coliziunilor cu obstacole sau limite
float cameraRadius = 0.6f;
//unghiul curent de rotatie (in grade sau radiani) al paletelor anemometrului
float spinnerAngle = 0.0f;

///----------------DEPLASARE Q/E; +/-  -------------------------------------------------------------------------------------------
//proceseaza deplasarea camerei
//transformarile scenei
//animatia anemometrului
void processMovement()
{
    //indica daca pozitia camerei s-a schimbat in cadrul curent
    bool moved = false;

    //miscare circulara automata a camerei
    //este activ turul automat
    if (autoTour)
    {
        ///---------------TASTA P - FUNCTII TRIGONOMETRICE-----------------------------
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
        ///TASTA W
        if (pressedKeys[GLFW_KEY_W])
        {
            //deplaseaza camera inainte
            myCamera.move(gps::MOVE_FORWARD, cameraSpeed);
            moved = true;
        }
        ///TASTA S
        if (pressedKeys[GLFW_KEY_S])
        {
            //deplaseaza camera inapoi
            myCamera.move(gps::MOVE_BACKWARD, cameraSpeed);
            moved = true;
        }
        ///TASTA A
        if (pressedKeys[GLFW_KEY_A])
        {
            //deplaseaza camera la stanga
            myCamera.move(gps::MOVE_LEFT, cameraSpeed);
            moved = true;
        }
        ///TASTA D
        if (pressedKeys[GLFW_KEY_D])
        {
            //deplaseaza camera la dreapta
            myCamera.move(gps::MOVE_RIGHT, cameraSpeed);
            moved = true;
        }
    }

    //rotirea intregii scene pe axa y cu q si e
    ///TASTA Q
    if (pressedKeys[GLFW_KEY_Q])
    {
        //roteste scena in sensul negativ al axei Y
        sceneAngleY -= 1.0f;
    }
    ///TASTA E
    if (pressedKeys[GLFW_KEY_E])
    {
        //roteste scena in sensul pozitiv al axei Y
        sceneAngleY += 1.0f; //--PAS 1--
    }

    ///scalarea scenei din tastele + si -
    //+
    if (pressedKeys[GLFW_KEY_EQUAL] || pressedKeys[GLFW_KEY_KP_ADD])
    {
        //mareste scala intregii scene
        sceneScale += 0.01f;
    }
    //-
    if (pressedKeys[GLFW_KEY_MINUS] || pressedKeys[GLFW_KEY_KP_SUBTRACT])
    {
        //micsoreaza scala scenei si o pastreaza la minim 0.2f ca sa nu dispara sau sa se inverseze
        sceneScale -= 0.01f;
        if (sceneScale < 0.2f) sceneScale = 0.2f;
    }

   
    ///-------------------VERIF DIST MINIMA FATA DE CENTRU(PREVINE APROPIERE EXCESIVA)--------------------------
    ///SUMA RAZELOR
    /// pt camera in raport cu obiect
    //extrage pozitia curenta a camerei din coloana a patra a inversei matricei view
    //opreste camera inainte sa intre prin obiectul camerei
    glm::vec3 currentCamPos = glm::vec3(glm::inverse(myCamera.getViewMatrix())[3]);

    //calculeaza distanta dintre camera si centrul tinta
    float distToTarget = glm::length(currentCamPos - targetCenter);

    //verifica daca camera a intrat in zona minima permisa (suma razelor)
    //normalizeaza vectorul daca e mai mic(sa nu vada obiectele cu fete taiate, texturi lipite)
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
            //ca sa ramana directia ok(fara salturi)
            pushDir = glm::normalize(currentCamPos - targetCenter);
        }
        else
        {
            //daca distanta e aproape zero, foloseste o directie implicita pe +Z 
            ///ca sa evite impartirea la zero / NaN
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

    ///--------------------------ACTUALIZARE MATRICE IN SHADERE---------------------
    //trimite matricea view actualizata in shader doar daca camera s-a miscat
    if (moved)
    {
        updateViewMatrix();
    }

    ///----------------------------ANIMATIE ANEMOMETRU(TASTA V)---------------------------
    //actualizeaza unghiul de rotatie pentru animatia anemometrului cand este pornita
    ///animatie pornita
    if (spinnerSpinning)
    {
        //aduna unghiul de rotatie si il mentine in intervalul [0, 360)
        //invarte cu 360*
        spinnerAngle += 1.2f;
        if (spinnerAngle >= 360.0f) spinnerAngle -= 360.0f;
    }
}

///-----------------WINDOW ------------------------ 
//creeaza fereastra openGL si initializeaza contextul
void initOpenGLWindow()
{
    //latime, inaltime fereastra + titlu
    myWindow.Create(1600, 900, "OpenGL Mountain Sunset - Patricia");

    //maximizeaza automat fereastra la pornire
    glfwMaximizeWindow(myWindow.getWindow());
}

///inregistreaza functiile callback pentru fereastra, tastatura si mouse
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

    //pt a ascunde cursorul si are deplasare continua
    glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

///initializeaza starile openGL(culoare fundal, depth test, face culling, srgb)
void initOpenGLState()
{
    //seteaza culoarea de fundal rece-curata (RGBA) folosita la curatarea ecranului
    glClearColor(0.72f, 0.76f, 0.84f, 1.0f);

    //defineste zona din fereastra (in pixeli) in care OpenGL deseneaza scena
    glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);

    //activeaza conversia automata sRGB la scrierea in framebuffer pentru culori mai naturale
    glEnable(GL_FRAMEBUFFER_SRGB);

    //activeaza testul de adancime (Z-buffer) 
    //ca obiectele din spate sa nu acopere obiectele din fata
    glEnable(GL_DEPTH_TEST);

    //accepta un fragment nou doar daca adancimea lui este mai mica decat cea deja salvata (mai aproape de camera)
    glDepthFunc(GL_LESS);

    //permite setarea dimensiunii punctelor din vertex shader (gl_PointSize)
    glEnable(GL_PROGRAM_POINT_SIZE);

    //activeaza eliminarea fetelor nevizibile pentru a creste performanta
    glEnable(GL_CULL_FACE);

    //elimina fetele orientate cu spatele (back faces) fata de camera
    glCullFace(GL_BACK);

    //stabileste ca fetele orientate in sens trigonometric (counter-clockwise) sunt fetele din fata
    glFrontFace(GL_CCW);

    //seteaza dimensiunea punctelor la 3 pixeli cand randarea este in modul GL_POINT (tasta 3)
    glPointSize(3.0f);
}

///---------------MAPARE TEXTURI SI DEFINIRE MATERIALE------------------------------------------
///--- PAS 2 --- a) incarcarea modelelor 3D din fisierele .obj -----------------------------------------------

//modelele 3d incarcate din fisiere .obj
gps::Model3D sceneBase;
gps::Model3D spinner;

//incarca modelele 3d din fisierele .obj
void initModels()
{
    //incarca baza scenei montane (teren, munti, brazi, cabana, elemente statice)
    sceneBase.LoadModel("models/scene_base/scene-base.obj");
    //incarca componenta animata (rotorul/anemometrul)
    spinner.LoadModel("models/anemometer_spinner/anemometer-spinner.obj");
}

///--- PAS 2 --- b) initializarea shader-ului principal si a skybox-ului ------------------------------------

//incarca si compileaza vertex si fragment shader-ul principal si shader-ul de shadow map
void initShaders()
{
    myBasicShader.loadShader(
        "shaders/basic.vert",
        "shaders/basic.frag"
    );

    shadowShader.loadShader(
        "shaders/shadow_depth.vert",
        "shaders/shadow_depth.frag"
    );
}

///------------------------------------SKYBOX----------------------------------------
//obiectul skybox (cubemap) si shader-ul dedicat cerului
gps::SkyBox mySkyBox;
gps::Shader skyboxShader;

//incarca fetele cubemap-ului si compileaza shader-ul pentru skybox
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

///--- PAS 2 --- c) trimiterea uniformelor si randarea unui obiect 3D ----------------------------------------

//locatiile uniformelor din shader initializate in initUniforms
GLint modelLoc; //loc matrice model(poz, rot si scalare obj in 3D)
GLint normalMatrixLoc; //loc matrice normala(transf corect normalelel la rot/scalare pt iluminare)
GLint lightDirLoc; //locatia directiei luminii directionale(din ce parte vin razele)
GLint lightColorLoc; //loc culorii si intensitatii luminii directtionale
GLint numPointLightsLoc;       //numarul activ de surse punctiforme (felinare + focuri)
GLint pointLightPositionsLoc;  //loc pozitiilor in lume ale surselor punctiforme
GLint pointLightColorLoc; //loc culorii luminii punctiforme
GLint useDiffuseTexLoc; //spune daca se foloseste diffuse texture(culore de baza)
GLint useSpecularTexLoc; //daca se foloseste textura specular(reflexiile)
GLint fallbackColorLoc; //loc culoare rez -> cand lipseste sau nu  textura diffuse
GLint alphaValueLoc; //loc val alpha(grad de opacitate-transparenta)
GLint fogDensityLoc; //locatia densitatii cetii aplicate in functie de distanta fata de camera

GLint lightSpaceMatrixLoc; //locatia uniform-ului lightSpaceMatrix pentru shadow mapping
GLint shadowMapLoc;        //locatia uniform-ului shadowMap pentru textura de adancime

///------------ valori implicite de iluminare si ceata
//valorile initiale pentru lumina punctiforma (aceeasi lumina pe toate sursele de foc / felinare) si densitatea cetii
std::vector<glm::vec3> pointLightPositions = {
    glm::vec3(0.0f, 2.2f,  2.0f), //coord pt sursa de lumina punctiforma
    glm::vec3(-3.5f, 2.0f,  1.5f), //felinar / sursa suplimentara
    glm::vec3(3.5f, 2.0f,  1.5f), //felinar / sursa suplimentara
    glm::vec3(-2.0f, 0.8f,  0.5f), //vatra rotunda / foc
    glm::vec3(-4.5f, 0.6f,  2.5f), //foc trepte
    glm::vec3(1.5f, 1.1f, -1.0f)  //foc masa
};
glm::vec3 pointLightColor = glm::vec3(1.0f, 0.72f, 0.30f); //culoare RGB a luminii punctiforme
float fogDensity = 0.025f;  //cat de deasa e ceata din scena

///activeaza programul shader  -> val initale pt matrice camera/proiectie, lum apus, lum punctiforma si ceata pt randare
///------- INITIALIZARE UNIFORME IN SHADER-UL PRINCIPAL (BasicShader) -------
// activeaza programul shader si seteaza valorile initiale pentru matrici, lumini, texturi, ceata si shadow map
void initUniforms()
{
    ///------- ACTIVARE SHADER SI LOCATII MATRICE DE BAZA -------
    // activeaza programul de shader inainte de a cauta locatii uniform si a trimite valori
    myBasicShader.useShaderProgram();

    // cauta locatia uniformei pentru matricea model (valoare trimisa ulterior pentru fiecare obiect)
    modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model");

    ///------- MATRICEA VIEW (DIN myCamera) -------
    //calculeaza matricea view curenta a camerei, ia locatia ei si o trimite in shader
    glm::mat4 view = myCamera.getViewMatrix();
    viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view");
    if (viewLoc != -1) glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

    ///------- MATRICEA NORMALELOR -------
    // cauta locatia uniformei pentru matricea normalelor (folosita la transformarea normalelor)
    normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");

    ///------- MATRICEA PROJECTION (PERSPECTIVA) -------
    // construieste matricea de proiectie perspectiva (fov 45 grade, raport latime/inaltime fereastra, near/far)
    glm::mat4 projection = glm::perspective(
        glm::radians(45.0f),
        (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
        0.1f,
        200.0f
    );

    //cauta locatia uniformei projection si trimite matricea initiala catre shader
    projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
    if (projectionLoc != -1) glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

    ///------- LUMINA DIRECTIONALA (DIRECTIE SI CULOARE) -------
    //normalizeaza vectorul de directie al luminii directionale si ii trimite locatia/valoarea in shader
    glm::vec3 lightDir = glm::normalize(glm::vec3(-0.6f, 0.22f, -0.75f));
    lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
    if (lightDirLoc != -1) glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

    //seteaza o culoare neutru-rece deschisa pentru lumina directionala ca sa nu ingalbeneasca zapada
    glm::vec3 lightColor = glm::vec3(0.92f, 0.94f, 1.0f);
    lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
    if (lightColorLoc != -1) glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    ///------- CAUTARE LOCATII UNIFORME (LUMINI PUNCTIFORME, MATERIALE, CEATA, SHADOW MAP) -------
    //face legatura intre numele uniformelor din shader-ul glsl si variabilele de locatie din c++
    lightIntensityLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightIntensity");
    numPointLightsLoc = glGetUniformLocation(myBasicShader.shaderProgram, "numPointLights");
    pointLightPositionsLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPositions");
    pointLightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightColor");
    pointLightIntensityLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightIntensity");
    useDiffuseTexLoc = glGetUniformLocation(myBasicShader.shaderProgram, "useDiffuseTex");
    useSpecularTexLoc = glGetUniformLocation(myBasicShader.shaderProgram, "useSpecularTex");
    fallbackColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "fallbackColor");
    alphaValueLoc = glGetUniformLocation(myBasicShader.shaderProgram, "alphaValue");
    fogColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "fogColor");
    fogDensityLoc = glGetUniformLocation(myBasicShader.shaderProgram, "fogDensity");

    //cauta si retine locatiile uniformelor folosite pentru shadow mapping
    lightSpaceMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightSpaceMatrix");
    shadowMapLoc = glGetUniformLocation(myBasicShader.shaderProgram, "shadowMap");

    ///------- TRIMITERE VALORI INITIALE (LUMINI PUNCTIFORME, INTENSITATI SI CEATA) -------
    //limiteaza numarul de lumini punctiforme active la maxim 8 si trimite numarul si pozitiile lor in shader
    int activeCount = static_cast<int>(pointLightPositions.size());
    if (activeCount > 8) activeCount = 8;
    if (numPointLightsLoc != -1) glUniform1i(numPointLightsLoc, activeCount);
    if (pointLightPositionsLoc != -1 && activeCount > 0)
    {
        glUniform3fv(pointLightPositionsLoc, activeCount, glm::value_ptr(pointLightPositions[0]));
    }

    //trimite valorile initiale pentru intensitatea luminilor, culoarea/intensitatea punctiforma si ceata
    if (lightIntensityLoc != -1) glUniform1f(lightIntensityLoc, lightIntensity);
    if (pointLightColorLoc != -1) glUniform3fv(pointLightColorLoc, 1, glm::value_ptr(pointLightColor));
    if (pointLightIntensityLoc != -1) glUniform1f(pointLightIntensityLoc, pointLightIntensity);
    if (fogColorLoc != -1) glUniform3fv(fogColorLoc, 1, glm::value_ptr(fogColor));
    if (fogDensityLoc != -1) glUniform1f(fogDensityLoc, fogDensity);
}

///------- RANDARE UN OBIECT 3D (MATRICI, ILUMINARE/TEXTURI SI DRAW) -------
// rimite matricile si parametrii de desenare pentru un obiect 3D si il randeaza
void renderObject(
    gps::Model3D& obj,
    const glm::mat4& objModel,
    gps::Shader& shader,
    bool useDiffuseTex,
    bool useSpecularTex,
    const glm::vec3& fallbackColor,
    float alphaValue
)
{
    ///------- ACTIVARE SHADER SI CALCUL MATRICI -------
    //activeaza programul shader primit ca parametru
    shader.useShaderProgram();

    //preia matricea view actualizata a camerei (din myCamera)
    glm::mat4 currentView = myCamera.getViewMatrix();
    //calculeaza matricea normalelor in view space (transpusa inversei currentView * objModel)
    //ca normalele sa ramana corecte chiar si cand obiectul este scalat neuniform
    glm::mat3 currentNormalMat = glm::mat3(glm::inverseTranspose(currentView * objModel));

    ///------- TRIMITERE MATRICE CATRE SHADER -------
    //trimite matricea view catre shader daca uniforma exista
    if (viewLoc != -1) glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(currentView));

    //trimite matricea model a obiectului (ex. sceneModel sau spinnerModel)
    if (modelLoc != -1) glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(objModel));

    //trimite matricea normalelor (3x3) folosita la calculele de iluminare
    if (normalMatrixLoc != -1) glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(currentNormalMat));

    ///------- TRIMITERE PARAMETRI DE MATERIAL / TEXTURARE -------
    //indica shader-ului daca foloseste textura diffuse (1) sau culoarea fallback (0)
    if (useDiffuseTexLoc != -1) glUniform1i(useDiffuseTexLoc, useDiffuseTex ? 1 : 0);

    //indica shader-ului daca foloseste textura specular (1) sau nu (0)
    if (useSpecularTexLoc != -1) glUniform1i(useSpecularTexLoc, useSpecularTex ? 1 : 0);

    //trimite culoarea de rezerva (rgb) folosita cand lipseste textura sau cand useDiffuseTex e fals
    if (fallbackColorLoc != -1) glUniform3fv(fallbackColorLoc, 1, glm::value_ptr(fallbackColor));

    //trimite valoarea alpha pentru transparenta / opacitate
    if (alphaValueLoc != -1) glUniform1f(alphaValueLoc, alphaValue);

    ///------- DESENARE GEOMETRIE -------
    // randeaza mesh-urile obiectului folosind shader-ul configurat 
    obj.Draw(shader);
}

///--- PAS 2 --- d) ordinea de randare in scena (shadow map, opace, skybox) --------------------------------

//deseneaza intreaga scena cadru cu cadru (harta de umbre, obiecte opace si skybox)
void renderScene()
{
    ///------- MATRICEA DE BAZA A SCENEI (VINE DIN processMovement -> sceneAngleY, sceneScale) -------
    //matricea model a scenei cu rotatia pe Y (Q/E) si scalarea (+/-)
    glm::mat4 sceneModel = buildSceneModelMatrix();

    ///------- MATRICEA ANEMOMETRULUI (VINE DIN sceneModel + processMovement -> spinnerAngle) -------
    //defineste punctul de pivot (centrul de rotatie) al anemometrului; aici este originea (0, 0, 0)
    glm::vec3 spinnerPivot = glm::vec3(0.0f, 0.0f, 0.0f);

    //porneste de la matricea scenei (scenemodel) ca anemometrul sa urmareasca rotatia/scalarea ei
    //si muta originea sistemului de coordonate in punctul de pivot (spinnerpivot)
    glm::mat4 spinnerModel = glm::translate(sceneModel, spinnerPivot);

    //aplica rotatia proprie a anemometrului in jurul axei verticale y (0, 1, 0)
    //converteste unghiul spinnerangle (actualizat la tasta v in processmovement) din grade in radiani
    spinnerModel = glm::rotate(spinnerModel, glm::radians(spinnerAngle), glm::vec3(0.0f, 1.0f, 0.0f));

    //readuce sistemul de coordonate inapoi din punctul de pivot (-spinnerpivot) la pozitia initiala,
    //pastrand rotatia aplicata in jurul acelui pivot
    spinnerModel = glm::translate(spinnerModel, -spinnerPivot);

    ///------- MATRICEA SPATIULUI LUMINII (VINE DIN POZITIA/DIRECTIA LUMINII) -------
    // calculeaza matricea lightSpaceMatrix (lightProjection * lightView) pentru shadow mapping
    glm::mat4 lightSpaceMatrix = computeLightSpaceMatrix();

    ///------- PASS 1: HARTA DE ADANCIME DIN PERSPECTIVA LUMINII -------
    //seteaza viewport-ul la rezolutia hertii de umbre
    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);

    //leaga framebuffer-ul in care se scrie doar adancimea fata de lumina
    glBindFramebuffer(GL_FRAMEBUFFER, depthMapFBO);

    //curata buffer-ul de adancime din cadrul anterior
    glClear(GL_DEPTH_BUFFER_BIT);

    //activeaza front-face culling pentru a reduce artefactele de umbra
    glCullFace(GL_FRONT);

    //activeaza shader-ul pentru calculul adancimii dinspre lumina
    shadowShader.useShaderProgram();

    //cauta locatiile uniformelor pentru matricea luminii si matricea model
    GLint shLightSpaceLoc = glGetUniformLocation(shadowShader.shaderProgram, "lightSpaceMatrix");
    GLint shModelLoc = glGetUniformLocation(shadowShader.shaderProgram, "model");

    //trimite lightSpaceMatrix in shader-ul de umbre
    if (shLightSpaceLoc != -1) glUniformMatrix4fv(shLightSpaceLoc, 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));

    //deseneaza baza scenei in harta de adancime folosind sceneModel
    if (shModelLoc != -1) glUniformMatrix4fv(shModelLoc, 1, GL_FALSE, glm::value_ptr(sceneModel));
    sceneBase.Draw(shadowShader);

    //deseneaza anemometrul in harta de adancime folosind spinnerModel
    if (shModelLoc != -1) glUniformMatrix4fv(shModelLoc, 1, GL_FALSE, glm::value_ptr(spinnerModel));
    spinner.Draw(shadowShader);

    //revine la back-face culling, la framebuffer-ul ecranului (0) si la dimensiunea ferestrei
    glCullFace(GL_BACK);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);

    ///------- CURATARE BUFFER PENTRU RANDAREA DIN CAMERA -------
    //sterge culoarea si adancimea inainte de randarea finala a scenei
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    ///------- PASS 2: !!!!!!!!!!!!!!!!!!!SHADOW MAPPING IN SHADER-UL PRINCIPAL -------
    //activeaza shader-ul principal al scenei
    myBasicShader.useShaderProgram();

    //trimite lightSpaceMatrix ca fragment shader-ul sa poata compara adancimea fata de lumina
    if (lightSpaceMatrixLoc != -1) glUniformMatrix4fv(lightSpaceMatrixLoc, 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));

    //leaga sampler-ul shadowMap la unitatea de textura 6 si incarca depthMapTex
    if (shadowMapLoc != -1) glUniform1i(shadowMapLoc, 6);
    glActiveTexture(GL_TEXTURE6);
    glBindTexture(GL_TEXTURE_2D, depthMapTex);
    glActiveTexture(GL_TEXTURE0);

    ///------- OBIECTE OPACE (RANDARE CU RENDEROBJECT) -------
    //deseneaza baza scenei cu textura diffuse activa (useDiffuseTex = true) si nuanta rece deschisa
    renderObject(sceneBase, sceneModel, myBasicShader, true, false, glm::vec3(0.90f, 0.93f, 0.97f), 1.0f);

    //deseneaza anemometrul cu matricea spinnerModel si culoare solida (useDiffuseTex = false)
    renderObject(spinner, spinnerModel, myBasicShader, false, false, glm::vec3(0.55f, 0.42f, 0.35f), 1.0f);

    ///------- SKYBOX (VINE DIN MYCAMERA SI DIMENSIUNILE FERESTREI) -------
    // preia matricea view actualizata a camerei si construieste matricea de proiectie perspectiva
    glm::mat4 currentView = myCamera.getViewMatrix();
    glm::mat4 currentProjection = glm::perspective(
        glm::radians(45.0f),
        (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
        0.1f,
        200.0f
    );
    // deseneaza skybox-ul in jurul scenei folosind view si projection
    mySkyBox.Draw(skyboxShader, currentView, currentProjection);
}

//------- ELIBERARE RESURSE LA INCHIDERE (CLEANUP) -------
// elibereaza resursele ferestrei si ale shadow map-ului la inchiderea aplicatiei
void cleanup()
{
    // sterge textura de adancime folosita la shadow mapping daca a fost creata
    if (depthMapTex != 0) glDeleteTextures(1, &depthMapTex);
    // sterge framebuffer-ul offscreen al shadow map-ului daca a fost creat
    if (depthMapFBO != 0) glDeleteFramebuffers(1, &depthMapFBO);
    // inchide si distruge fereastra / contextul opengl
    myWindow.Delete();
}

///---------------------------------------------MAIN---------------------------------------
int main(int argc, const char* argv[])
{
    ///------- INITIALIZARE FEREASTRA GLFW / CONTEXT OPENGL -------
    try
    {
        //creeaza fereastra si initializeaza contextul opengl
        initOpenGLWindow();
    }
    catch (const std::exception& e)
    {
        //afiseaza eroarea si iese din program daca initializarea ferestrei esueaza
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    ///------- INITIALIZARI SCENA, SHADERE, SHADOW MAP SI SKYBOX -------
    //configureaza starile opengl (ex. depth test, culling)
    initOpenGLState();
    //incarca modelele 3d din scena (ex. baza scenei, anemometrul)
    initModels();
    //incarca si compileaza shaderele (shader principal, shadow shader, skybox shader)
    initShaders();
    //creeaza framebuffer-ul si textura pentru harta de umbre
    initShadowMap();
    //incarca texturile cubemap pentru skybox
    initSkyBox();
    //obtine locatiile uniformelor si trimite valorile initiale catre shadere
    initUniforms();
    //leaga callback-urile pentru tastatura, mouse si redimensionarea ferestrei
    setWindowCallbacks();

    //verifica daca au aparut erori opengl in timpul initializarii
    glCheckError();

    ///------- BUCLA PRINCIPALA DE RANDARE -------
    //memoreaza timpul cadrului anterior pentru calculul intervalului dintre cadre
    double lastFrameTime = glfwGetTime();

    //FEREASTRA NU TREB INCHISA
    while (!glfwWindowShouldClose(myWindow.getWindow()))
    {
        //calculeaza timpul scurs intre cadrul anterior si cadrul curent
        double currentFrameTime = glfwGetTime();
        float deltaTime = static_cast<float>(currentFrameTime - lastFrameTime);
        lastFrameTime = currentFrameTime;

        ///limiteaza deltaTime la maxim 0.1s
        //(ex. dupa o pauza sau mutare de fereastra) ca sa nu sara miscarea
        if (deltaTime > 0.1f) deltaTime = 0.1f;

        //actualizeaza camera, transformarile scenei (q/e, +/-), limita de distanta si animatia (v)
        processMovement();
        //deseneaza shadow map-ul, obiectele opace si skybox-ul folosind valorile actualizate
        renderScene();

        //proceseaza evenimentele de intrare (tastatura, mouse, inchidere fereastra)
        glfwPollEvents();
        //schimba back buffer cu front buffer pentru a afisa cadrul desenat pe ecran
        glfwSwapBuffers(myWindow.getWindow());

        //verifica eventualele erori opengl aparute in cadrul curent
        glCheckError();
    }

    ///------- CURATARE FINALA SI IESIRE DIN APLICATIE -------
    // elibereaza texturile, framebuffer-ul si fereastra inainte de terminarea programului
    cleanup();
    return EXIT_SUCCESS;
}