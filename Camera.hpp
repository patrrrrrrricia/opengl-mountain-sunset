#ifndef Camera_hpp
#define Camera_hpp

#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
//-----------------------------------------------CAMERA.HPP-----------------------------------------------
//fis header, declar clasa Camera(tipuri de date, atribute, semnaturile functiilor)
namespace gps
{

    //directiile posibile de deplasare a camerei in scena
    enum MOVE_DIRECTION { MOVE_FORWARD, MOVE_BACKWARD, MOVE_RIGHT, MOVE_LEFT };

    //clasa care gestioneaza pozitia, orientarea si matricea de vizualizare a camerei
    class Camera
    {

    public:
        //constructorul camerei: initializeaza pozitia, tinta si vectorul sus
        Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp);

        //returneaza matricea view calculata cu glm::lookAt()
        glm::mat4 getViewMatrix();

        //actualizeaza pozitia camerei in functie de directie si viteza
        void move(MOVE_DIRECTION direction, float speed);

        // actualizeaza orientarea camerei pe baza unghiurilor pitch si yaw
        // yaw - rotatie stanga/dreapta in jurul axei y
        // pitch - rotatie sus/jos in jurul axei x
        void rotate(float pitch, float yaw);

    private:
        //pozitia curenta a camerei in coordonate mondiale
        glm::vec3 cameraPosition;

        //punctul spre care este indreptata camera
        glm::vec3 cameraTarget;

        //vectorul unitar care indica directia inainte a camerei
        glm::vec3 cameraFrontDirection;

        //vectorul unitar care indica directia dreapta a camerei
        glm::vec3 cameraRightDirection;

        //vectorul unitar care indica directia sus a camerei
        glm::vec3 cameraUpDirection;
    };
}

#endif /* Camera_hpp */
