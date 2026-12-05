<div align="center">
  <a href="https://github.com/NeuronActivation/spear">
    <img width="168" src="spear.png" alt="SPEAR logo"></img>
  </a>
  <h1>
    SPEAR – Simple Powerful Engine for Advanced Rendering
  </h1>
</div>

SPEAR is a small C++20 game engine with two rendering backends, Vulkan and OpenGL, built on SDL3 and Bullet physics.

> **Status:** in active development. The API is not stable and changes between commits.
> See [ROADMAP.md](../docs/ROADMAP.md) for known issues and planned work.

## Features

- **Rendering backends**: Vulkan (the primary backend) and OpenGL, behind shared base classes for renderers, shaders, textures and models.
- **Models**: OBJ/MTL and glTF 2.0 (`.gltf`/`.glb`) loading, plus glTF skeletal and node animation.
- **Primitives**: cubes, textured cubes (with a different texture per face), spheres, quads and 3D sprites. Sprites support alpha cutoff, unlit, double-sided and shadow options.
- **Lighting**: a directional sun with a shadow map, point lights with cube-map shadows, emissive materials and ambient light.
- **Effects**: a GPU smoke particle system (compute-simulated in Vulkan), plus global saturation control.
- **Physics**: Bullet rigid bodies and raycasts.
- **UI** (Vulkan): text, 2D quads and menu lists.
- **Audio**: spatial sound effects through SDL3_mixer.
- **Input**: an SDL event abstraction that also accepts injected events, an event handler with key and event callbacks, and a first-person movement controller.
- **Scenes**: scene containers and a scene manager for switching between scenes, and timed events.
- **Shaders**: written in GLSL and compiled at runtime (shaderc/glslang for Vulkan).

## Repository layout

```
engine/
  include/spear/   Public headers (spear.hh, spear_vulkan.hh, spear_opengl.hh are umbrella headers)
  src/             Engine sources
  shaders/         GLSL shaders, compiled at runtime
  assets/          Sample textures, icon and the Kenney "Cube Pets" models
  third_party/     cgltf, stb_image
runtime/
  vulkan/          Example application using the Vulkan backend
  opengl/          Example application using the OpenGL backend
flake.nix          Nix development shell with every dependency
```

## Dependencies

- A C++20 compiler and CMake ≥ 3.27 (Ninja recommended)
- SDL3, SDL3_image, SDL3_ttf, SDL3_mixer
- Vulkan headers and loader, shaderc, glslang, SPIRV-Tools
- OpenGL and GLEW
- Bullet Physics
- glm

On Nix, `nix develop` provides all of them, including the Vulkan validation layers.

## Building and running

The engine builds as a static library (`spear`) as part of an application. To build and run an example:

```sh
nix develop          # or install the dependencies above yourself

cd runtime/vulkan    # or runtime/opengl
cmake -S . -B build -G Ninja
cmake --build build
./build/spear-application-vulkan   # or ./build/spear-application-opengl
```

In the Vulkan example, WASD moves, Space jumps, Ctrl crouches, Shift walks silently, the mouse looks around, and Esc quits.

Assets are found through `SPEAR_ROOT`, which is set at configure time to the absolute path of `engine/`. `spear::getAssetPath("file.png")` resolves to `engine/assets/file.png`.

## Using SPEAR in your own project

Add the engine as a subdirectory and link against `spear`:

```cmake
cmake_minimum_required(VERSION 3.27)
project(my-game)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_subdirectory(path/to/spear/engine spear)
add_executable(my-game main.cc)
target_link_libraries(my-game spear)
```

Then include the umbrella header for your backend:

```cpp
#include <spear/spear_vulkan.hh>

int main()
{
    spear::VulkanWindow window("My game", {1280, 720});
    spear::rendering::vulkan::Renderer renderer(window);
    spear::Camera camera(glm::vec3(0.0f, 1.0f, 8.0f));
    renderer.setCamera(&camera);

    spear::SceneManager scenes;
    // ...create objects, add them to a scene, and loadScene() it...

    while (true)
    {
        renderer.setScene(scenes.getCurrentScene());
        renderer.render();
        window.update();
    }
}
```

[`runtime/vulkan/main.cc`](../runtime/vulkan/main.cc) is the most complete example. It covers textures, OBJ and glTF models, lighting, shadows, smoke, physics and input.

## Development

- **Formatting**: code follows [`.clang-format`](../.clang-format). CI fails on unformatted `*.cc`/`*.hh` files, so run `clang-format -i` on changed files before committing.
- **API docs**: run `doxygen Doxyfile` from `engine/`. The HTML is written to `docs/html/`, which is git-ignored.
- **Naming**: headers use `.hh`, sources `.cc`, members `m_camelCase`, and namespaces follow the directory layout (for example `spear::rendering::vulkan`).

## License

SPEAR is licensed under the GNU General Public License v2.0; see [LICENSE](../LICENSE). The bundled "Cube Pets" models are by Kenney; see [`engine/assets/cube_pets/License.txt`](../engine/assets/cube_pets/License.txt).
