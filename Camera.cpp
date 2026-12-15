#include "Camera.hpp"
#include <cmath>

namespace gps
{
    //------------------------------------------------------------CONSTRUCTOR CAMERA----------------------------------------------------------------
    //defineste clasa camera care def pozitia, orientarea si deplasarea camerei virtuale in lumea 3D si construieste ViewMatrix trimisa in shader
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp)
    {
        //TODO
        //pozitia initiala a camerei in spatiu(unde sta camera in 3D la inceput)
        this->cameraPosition = cameraPosition;

        //punctul spre care priveste initial camera(din scena)
        this->cameraTarget = cameraTarget;

        //normalizeaza vectorul sus primit ca parametru
        //(normalizare - pastreaza directia exacta, aduce lung la 1 -> vector unitate)
        //reper pt a sti orientarea camerei
        this->cameraUpDirection = glm::normalize(cameraUp);

        //calculeaza directia inainte normalizata de la camera spre tinta
        //sus jos
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);

        //calculeaza directia dreapta prin produs vectorial intre directia inainte si sus + normalizare
        //pt stanga dreapta
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, this->cameraUpDirection));
    }

    //------------------------------------------------------------VIEW MATRIX-----------------------------------------------------------------------
    //returneaza matricea de vizualizare(view) folosind glm::lookAt()
    //transf coord din world space(spatiul luminii) in viewspace(spatiul camerei)
    //model->view->projection
    //lookAt() - construieste ViewMatrix: unde sta camera, spre ce punct se uita si care e directia sus
    glm::mat4 Camera::getViewMatrix()
    {
        //TODO
        return glm::lookAt(this->cameraPosition, this->cameraPosition + this->cameraFrontDirection, this->cameraUpDirection);
    }

    //------------------------------------------------------------CAMERA MOVE DIRECTION------------------------------------------------------------
    //actualizeaza parametrii camerei la o miscare de translatie
    //(deplasarea camerei dintr un loc in altul in spatiu-fara rotire)
    //muta camera intr o directie aleasa
    void Camera::move(MOVE_DIRECTION direction, float speed)
    {
        switch (direction)
        {
            case MOVE_FORWARD: //inainte
                //deplaseaza camera inainte de-a lungul directiei frontale
                //speed - vectori normalizati(nu modif viteza/scara)
                this->cameraPosition += this->cameraFrontDirection * speed;
                break;
            case MOVE_BACKWARD: //inapoi
                //deplaseaza camera inapoi fata de directia frontala(sens invers)
                this->cameraPosition -= this->cameraFrontDirection * speed;
                break;
            case MOVE_RIGHT: //dreapta
                //deplaseaza camera la dreapta pe axa laterala
                this->cameraPosition += this->cameraRightDirection * speed;
                break;
            case MOVE_LEFT: //stanga
                //deplaseaza camera la stanga pe axa laterala
                this->cameraPosition -= this->cameraRightDirection * speed;
                break;
        }
        //actualizeaza tinta camerei in functie de noua pozitie si directia frontala
        this->cameraTarget = this->cameraPosition + this->cameraFrontDirection;
    }


    //------------------------------------------------------------------CAMERA ROTATION------------------------------------------------------------
    //roteste orientarea camerei pe loc (stanga-dreapta si sus-jos fara schimbarea pozitiei)
    //actualizeaza parametrii camerei la o rotatie
    //yaw   - rotatia camerei in jurul axei y (stanga/dreapta)
    //pitch - rotatia camerei in jurul axei x (sus/jos)
    void Camera::rotate(float pitch, float yaw)
    {
        //calculeaza noul vector de directie din unghiurile pitch si yaw convertite in radiani
        glm::vec3 front;

        //x = cat ma uit pe axa x (stanga/dreapta)
        //   yaw = 0°  -> cos(0°)  = 1 -> maxim pe axa x
        //   yaw = 90° -> cos(90°) = 0 -> 0 pe axa x
        //se inmulteste cu cos(pitch): daca ma uit in sus/jos, partea orizontala scade
        //   pitch = 0°  -> cos(0°)  = 1 (orizontal complet)
        //   pitch = 90° -> cos(90°) = 0 (nimic pe orizontala)
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));

        //y = cat de sus sau de jos ma uit (pe axa verticala y)
        //   pitch = 0°   (ma uit drept)   -> sin(0°)   = 0  -> y = 0, nu urc/cobor deloc(nimic pe verticala)
        //   pitch = 90°  (ma uit in sus)  -> sin(90°)  = 1  -> y = 1, privire verticala in sus(cateta opusa)
        //   pitch = -90° (ma uit in jos)  -> sin(-90°) = -1 -> y = -1, privire verticala in jos
        front.y = sin(glm::radians(pitch));

        //z = cat ma uit pe axa z (inainte/inapoi)
        //   yaw = 0° (de pe axa X)  -> sin(0°)  = 0 -> 0 pe axa z (pe Z nu am nimic) 
        //   yaw = 90° -> sin(90°) = 1 -> maxim pe axa z(rotire cu 90 grade)
        //inmultit tot cu cos(pitch) pentru scurtarea proiectiei orizontale la inclinare sus/jos
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

        //---DIRECTIE NOUA
        //cameraFrontDirection e doar o directie (vector unitar, lungime 1), nu un punct din spatiu
        //actualizeaza si normalizeaza vectorul inainte
        this->cameraFrontDirection = glm::normalize(front);
        
        //---DREAPTA NOUA
        //recalculeaza vectorul dreapta(perpendicular pe front si pe axa verticala globala (0, 1, 0))
        //normalizat ca sa ramana vector unitar (lungime 1)
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));

        //---SUS NOU
        //recalculeaza vectorul sus local (perpendicular pe right si pe front), astfel incat
        //daca inclini camera sus/jos (pitch), "sus-ul" camerei ramane ortogonal pe directia de privire
        this->cameraUpDirection = glm::normalize(glm::cross(this->cameraRightDirection, this->cameraFrontDirection));

        //TINTA NOUA
        //cameraTarget e un punct din spatiu: un pas (lungime 1) in fata camerei, pe noua directie
        //actualizeaza tinta camerei pe noua directie de privire
        this->cameraTarget = this->cameraPosition + this->cameraFrontDirection;
    }
}
