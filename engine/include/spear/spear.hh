#ifndef SPEAR_SPEAR_HH
#define SPEAR_SPEAR_HH

#include <spear/animation/animator.hh>
#include <spear/animation/skeleton.hh>
#include <spear/audio/audio.hh>
#include <spear/camera.hh>
#include <spear/create_scene.hh>
#include <spear/event_handler.hh>
#include <spear/game_object.hh>
#include <spear/input.hh>
#include <spear/material.hh>
#include <spear/mesh.hh>
#include <spear/model/gltf_loader.hh>
#include <spear/model/obj_loader.hh>
#include <spear/movement_controller.hh>
#include <spear/scene.hh>
#include <spear/scene_manager.hh>
#include <spear/spear_root.hh>
#include <spear/time.hh>
#include <spear/transform.hh>

// physics
#include <spear/physics/bullet/object.hh>
#include <spear/physics/bullet/object_data.hh>
#include <spear/physics/bullet/raycast.hh>
#include <spear/physics/bullet/world.hh>
#include <spear/physics/constants.hh>
#include <spear/physics/physics_object.hh>

// rendering core
#include <spear/rendering/api.hh>
#include <spear/rendering/base_model.hh>
#include <spear/rendering/base_renderer.hh>
#include <spear/rendering/base_shader.hh>
#include <spear/rendering/base_sprite_3d.hh>
#include <spear/rendering/base_texture.hh>
#include <spear/rendering/shader_type.hh>
#include <spear/rendering/shapes/shape.hh>
#include <spear/rendering/shapes/textured_shape.hh>

// UI base classes
#include <spear/ui/base_menu_list.hh>
#include <spear/ui/base_quad_2d.hh>
#include <spear/ui/base_text.hh>
#include <spear/ui/base_ui_renderer.hh>

#endif
