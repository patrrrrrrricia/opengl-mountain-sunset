#include "Camera.hpp"
#include <cmath>

namespace gps {

    // constructorul camerei
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        // seteaza pozitia initiala a camerei in spatiu
        this->cameraPosition = cameraPosition;
        // seteaza punctul spre care priveste initial camera
        this->cameraTarget = cameraTarget;
        // normalizeaza vectorul sus primit ca parametru
        this->cameraUpDirection = glm::normalize(cameraUp);

        // calculeaza directia inainte normalizata de la camera spre tinta
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);
        // calculeaza directia dreapta prin produs vectorial intre directia inainte si sus
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, this->cameraUpDirection));
    }

    // returneaza matricea de vizualizare (view) folosind glm::lookAt()
    glm::mat4 Camera::getViewMatrix() {
        return glm::lookAt(this->cameraPosition, this->cameraPosition + this->cameraFrontDirection, this->cameraUpDirection);
    }

    // actualizeaza parametrii camerei la o miscare de translatie
    void Camera::move(MOVE_DIRECTION direction, float speed) {
        switch (direction) {
        case MOVE_FORWARD:
            // deplaseaza camera inainte de-a lungul directiei frontale
            this->cameraPosition += this->cameraFrontDirection * speed;
            break;
        case MOVE_BACKWARD:
            // deplaseaza camera inapoi fata de directia frontala
            this->cameraPosition -= this->cameraFrontDirection * speed;
            break;
        case MOVE_RIGHT:
            // deplaseaza camera la dreapta pe axa laterala
            this->cameraPosition += this->cameraRightDirection * speed;
            break;
        case MOVE_LEFT:
            // deplaseaza camera la stanga pe axa laterala
            this->cameraPosition -= this->cameraRightDirection * speed;
            break;
        }
        // actualizeaza tinta camerei in functie de noua pozitie si directia frontala
        this->cameraTarget = this->cameraPosition + this->cameraFrontDirection;
    }

    // actualizeaza parametrii camerei la o rotatie
    // yaw - rotatia camerei in jurul axei y (stanga/dreapta)
    // pitch - rotatia camerei in jurul axei x (sus/jos)
    void Camera::rotate(float pitch, float yaw) {
        // calculeaza noul vector de directie din unghiurile pitch si yaw convertite in radiani
        glm::vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

        // actualizeaza si normalizeaza vectorul inainte
        this->cameraFrontDirection = glm::normalize(front);
        // recalculeaza vectorul dreapta raportat la axa verticala globala (0, 1, 0)
        this->cameraRightDirection = glm::normalize(glm::cross(this->cameraFrontDirection, glm::vec3(0.0f, 1.0f, 0.0f)));
        // recalculeaza vectorul sus perpendicular pe dreapta si inainte
        this->cameraUpDirection = glm::normalize(glm::cross(this->cameraRightDirection, this->cameraFrontDirection));
        // actualizeaza tinta camerei pe noua directie de privire
        this->cameraTarget = this->cameraPosition + this->cameraFrontDirection;
    }
}