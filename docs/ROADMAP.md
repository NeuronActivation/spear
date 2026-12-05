# SPEAR Roadmap

This roadmap is grouped by priority rather than by date. Earlier phases fix correctness and stability problems that later features would be built on.

Status: ✅ done · 🚧 in progress · ⬜ planned

---

## Phase 0: Bug fixes (done)

Fixed in `530bb33`:

- ✅ `vulkan::Texture` move freed its image memory twice and leaked on move assignment.
- ✅ `Scene::emplaceObjects` inserted an empty range, so nothing was added.
- ✅ Physics-to-render sync translated by the absolute physics position, so objects drifted. `applyGravity` also applied gravity on top of the dynamics world's own.
- ✅ `SceneManager` held a pointer into a `std::vector`, which dangled after `addScene`.
- ✅ `Time` ran an idle thread and called event callbacks while holding its lock, so a callback calling `addEvent` deadlocked.

---

## Phase 1: Vulkan correctness

These problems can cause GPU hangs, corrupted frames or crashes on some hardware.

- ⬜ **Enable validation layers** in debug builds, with a debug messenger. The Nix shell already provides the layers.
- ⬜ **Fix per-image vs per-frame synchronization.** Command buffers and lighting uniforms (`m_sunFrames`) are indexed by swapchain image, but fences are indexed by frame in flight. Track an `imagesInFlight` fence or index these resources by frame.
- ⬜ **Reset the in-flight fence just before `vkQueueSubmit`**, not before image acquire. An early return between the two currently leaves the fence unsignaled and hangs the next frame.
- ⬜ **Pick the physical device and queue family properly.** Currently any device counts as suitable and queue family 0 is assumed to support both graphics and present. Prefer a discrete GPU and check present support.
- ⬜ **Destroy the surface and instance** on shutdown.
- ⬜ **Remove `vkDeviceWaitIdle`/`vkQueueWaitIdle` from hot paths** (`Text`, `Quad2D`, `MenuList` updates, texture uploads). Replace them with per-frame deferred deletion queues.
- ⬜ **Use dynamic viewport and scissor state**, so resizing the window doesn't rebuild every pipeline. Recreate the render pass if the surface format changes.
- ⬜ **Adopt [VMA](https://github.com/GPUOpen-LibrariesAndSDKs/VulkanMemoryAllocator)** in place of one `vkAllocateMemory` per resource and the duplicated `memoryType` helpers.
- ⬜ **Replace the global `g_frameContext`** with an explicit render context passed to draw calls, or with a draw list the renderer records.

## Phase 2: Build, tooling and quality

- ⬜ Stop forcing `CMAKE_BUILD_TYPE Debug`; only default it when unset.
- ⬜ Drop the redundant `-std=c++20` flag and the global `include_directories` (which uses the wrong `SDL_INCLUDE_DIRS` variable); rely on imported targets.
- ⬜ Make asset lookup relocatable instead of baking in the absolute `SPEAR_ROOT` path.
- ⬜ Add `install()` and exported CMake targets, so games can `find_package(spear)`.
- ⬜ Add a unit test suite (math and transforms, loaders, `Scene`/`SceneManager`, `Time` events) and run it in CI.
- ⬜ Add a CI build job for both runtimes, with an ASan/UBSan configuration.
- ⬜ Add a logging facility with levels, replacing the unconditional `std::cout`/`std::cerr` output.
- ⬜ Make error handling consistent: throw on unrecoverable setup errors, and never leave half-initialized objects.

## Phase 3: Engine architecture

- ⬜ **Add a real game loop**: a fixed-timestep physics update, a variable-rate render, and an explicit update phase separate from `Scene::update`, which only renders today. Replace the example's hard-coded `stepSimulation(1/60)` and `SDL_Delay(16)`.
- ⬜ **Fix world ownership in the examples.** `runtime/vulkan/main.cc` copy-constructs a `btDiscreteDynamicsWorld` into a `shared_ptr`. Share the world the `World` class owns instead.
- ⬜ **Use composition instead of the `GameObject` inheritance chain.** Every renderable object currently is a Bullet rigid body and a `Transform`. Split this into a transform, an optional physics body and an optional renderable, or move to a lightweight ECS.
- ⬜ **Support more collider shapes**, such as sphere, capsule, convex hull and mesh, instead of always `btBoxShape`.
- ⬜ **Sync full transforms (position and rotation)** from physics to rendering, including after physics is stepped.
- ⬜ **Clean up the backend abstraction.** Remove methods that one backend can't implement (`vulkan::Texture::bind` just prints an error), and share more code between the OpenGL and Vulkan shapes and models.
- ⬜ Use a monotonic counter for object and scene IDs instead of a fresh RNG per ID. Stop seeding random scene names from `std::time`.
- ⬜ Clean shutdown instead of calling `exit(0)` from input callbacks.

## Phase 4: Features

- ⬜ **Asset manager**: cache and share textures, meshes and shaders by path, and own the descriptor pools and layouts that applications create by hand today.
- ⬜ **Materials**: a PBR metallic-roughness model to match glTF, normal maps, and mipmapped textures.
- ⬜ **Scene serialization**: save and load scenes from a text format.
- ⬜ **Rendering**: frustum culling, instancing, cascaded sun shadows, MSAA, and HDR with tonemapping.
- ⬜ **UI**: bring the Vulkan UI widgets to OpenGL (or settle on a single UI path), and add layout and input focus.
- ⬜ **Audio**: music streaming and listener/emitter components tied to scene objects.
- ⬜ **Platforms**: verify and document Windows (MSYS2) and macOS (MoltenVK) builds.

## Phase 5: Documentation

- ⬜ A getting-started tutorial that builds a minimal game step by step.
- ⬜ Published Doxygen API reference.
- ⬜ Architecture overview covering the frame lifecycle, backend structure and object ownership rules.

---

Contributions are welcome. Open an issue or PR against [NeuronActivation/spear](https://github.com/NeuronActivation/spear) and mention which roadmap item it addresses.
