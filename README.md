# OpenGL Mountain Sunset

## Overview
An interactive 3D mountain scene built with **Modern OpenGL (GLSL 410 Core), C++, and GLM**, designed to explore real-time lighting, shadow mapping, camera navigation, and atmospheric effects. The application combines a directional sunset/daylight source and local warm point lights with PCF 3x3 shadows, distance-based exponential-squared fog, and interactive controls for camera tours, scene transformations, and day/night transitions.

---

## Tech Stack
- **Graphics API & Shaders:** OpenGL 4.1 Core, GLSL (`basic.vert`, `basic.frag`, `shadow_depth.*`, `skybox.*`)
- **Language & Math:** C++17+, GLM (`glm::mat4`, `glm::vec3`, `glm::lookAt`, `glm::perspective`, `glm::rotate`)
- **Windowing & Extension Loading:** GLFW, GLEW, Custom `Model3D`, `Camera`, and `SkyBox` modules

![OpenGL](https://img.shields.io/badge/OpenGL-4.1_Core-ECCACB.svg?style=for-the-badge&logo=opengl&logoColor=3B3B3B) ![C++](https://img.shields.io/badge/C++-17+-FCFAFA.svg?style=for-the-badge&logo=cplusplus&logoColor=3B3B3B) ![GLSL](https://img.shields.io/badge/GLSL-Shaders-ECCACB.svg?style=for-the-badge)

![GLFW](https://img.shields.io/badge/GLFW-Window_%26_Input-3B3B3B.svg?style=for-the-badge) ![GLEW](https://img.shields.io/badge/GLEW-Extensions-3B3B3B.svg?style=for-the-badge) ![GLM](https://img.shields.io/badge/GLM-3D_Math-3B3B3B.svg?style=for-the-badge)

---

## Core Functionality
- **Lighting & Shadows:**
  - Directional light with cool-tinted ambient, diffuse, and specular components computed in *Eye/View Space*.
  - Multi-source point lights (lanterns / warm local sources) with constant-linear-quadratic distance attenuation.
  - Shadow mapping using a `2048x2048` depth map (`depthMapFBO`) and **PCF 3x3** filtering with adaptive normal bias to reduce shadow acne.
- **Atmosphere & Environment:**
  - Distance-based exponential-squared fog (`fogFactor`) blended with `fogColor` and `alphaValue`.
  - Cubemap `SkyBox` and smooth **Day / Night mode** toggle (`N` key).
- **Interactive Controls & Animations:**
  - Manual camera movement (`W`, `A`, `S`, `D`), mouse look (`yaw` & `pitch`), and minimum distance collision protection around `targetCenter`.
  - Automatic circular camera orbit (`P` key), scene rotation (`Q` / `E`), uniform scaling (`+` / `-`), view reset (`R`), polygon modes (`1`–`4`), and anemometer rotation (`V` key).

---

## Project Structure
The project follows a modular rendering and scene-control structure:
- **Main Loop & Scene State (`main.cpp`)**: Initializes GLFW/GLEW, shadow map FBO, models, shaders, uniforms, input callbacks, and the render loop.
- **Shaders (`shaders/`)**: `basic.frag` / `basic.vert` for main shading, fog, and PCF shadows; `shadow_depth.*` for the light-space depth pass; `skybox.*` for the sky cubemap.
- **3D Models & Assets (`models/`, `skybox/`, `photo/`)**: Static mountain scene (`scene-base.obj`), animated anemometer (`anemometer-spinner.obj`), cubemap textures, and visual documentation diagrams/captures.
- **Scene Helpers (`Camera`, `Model3D`, `SkyBox`, `Shader`, `Window`)**: Encapsulate camera matrices, mesh loading, shader compilation, and window management.

---

## Visual Documentation

### Scene Captures & Controls
| Night Mode (`night.png`) | Skybox & Aurora (`skybox_aurora.png`) | PCF Shadows (`umbre.png`) |
| :---: | :---: | :---: |
| <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/night.png"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/skybox_aurora.png"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/umbre.png"> |
| **Solid Mode (`tasta1.png`)** | **Wireframe Mode (`tasta2.png`)** | **Point Mode (`tasta3.png`)** |
| <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/tasta1.png"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/tasta2.png"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/tasta3.png"> |

### Shading, Fog & Shadow Diagrams
| Ambient Lighting (`ambient.jfif`) | Directional Light (`lum_dir.jfif`) | Point Lights (`lum_punctiforma.jfif`) |
| :---: | :---: | :---: |
| <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/ambient.jfif"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/lum_dir.jfif"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/lum_punctiforma.jfif"> |
| **PCF Loop (`bucla_pcf.jfif`)** | **Distance Fog (`ceata_dist.jfif`)** | **Light Volume (`cutie_lumina.jfif`)** |
| <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/bucla_pcf.jfif"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/ceata_dist.jfif"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/cutie_lumina.jfif"> |

### Coordinate Spaces, Camera & Transformations
| World Space (`world_space.jfif`) | Pitch & Yaw (`pitch_yaw.jfif`) | `cos` & `sin` (`cos_sin.jfif`) |
| :---: | :---: | :---: |
| <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/world_space.jfif"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/pitch_yaw.jfif"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/cos_sin.jfif"> |
| **Camera Move (`camera_move.jfif`)** | **Camera Collision (`coliziunea_camere.jfif`)** | **Scene Rotation (`rotate.jfif`)** |
| <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/camera_move.jfif"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/coliziunea_camere.jfif"> | <img width="250" src="https://raw.githubusercontent.com/patrrrrrrricia/opengl-mountain-sunset/main/photo/rotate.jfif"> |

---

© 2026 OpenGL Mountain Sunset | Developed by [**𝐋𝐞𝐨𝐧𝐭𝐞 𝐏𝐚𝐭𝐫𝐢𝐜𝐢𝐚-𝐌𝐢𝐫𝐚𝐛𝐞𝐥𝐚**](https://patrrrrrrricia.github.io/glowing-button/)
