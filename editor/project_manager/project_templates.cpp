/**************************************************************************/
/*  project_templates.cpp                                                 */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             GODOT ENGINE                               */
/*                        https://godotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

// SPDX-License-Identifier: MIT
// Copyright (c) Rebot contributors

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/string/translation.h"
#include "editor/project_manager/project_operations.h"

PackedStringArray ProjectOperations::template_names() {
	return { "Empty 2D", "Empty 3D", "2D Platformer", "3D First Person", "3D Third Person", "Animation Studio", "Cinematic Production" };
}

String ProjectOperations::template_description(int p_template) {
	switch (p_template) {
		case 0:
			return TTR("A blank Node2D scene for canvas artwork, sprites or a game.");
		case 1:
			return TTR("An empty Node3D root for building your own world.");
		case 2:
			return TTR("Move with the arrow keys and jump with Space. Includes a GDScript controller, floor and physics shapes.");
		case 3:
			return TTR("Explore a lit stage. Arrow keys move and turn the first-person GDScript controller.");
		case 4:
			return TTR("Follow a character with a chase camera. Arrow keys move and turn the GDScript controller.");
		case 5:
			return TTR("An editable 2D motion loop with a polygon and an AnimationPlayer position track.");
		case 6:
			return TTR("A lit 3D set with a looping camera dolly. Edit the camera keys in AnimationPlayer.");
	}
	return String();
}

namespace {
const char *platformer_scene = R"SCENE([sub_resource type="GDScript" id="Controller"]
script/source = "extends CharacterBody2D

func _physics_process(delta):
	velocity.x = Input.get_axis(\"ui_left\", \"ui_right\") * 260.0
	velocity.y += 1200.0 * delta
	if is_on_floor() and Input.is_action_just_pressed(\"ui_accept\"):
		velocity.y = -510.0
	move_and_slide()
	if position.y > 800:
		position = Vector2(220, 200)
		velocity = Vector2.ZERO
"

[sub_resource type="RectangleShape2D" id="Floor"]
size = Vector2(840, 48)

[sub_resource type="RectangleShape2D" id="Player"]
size = Vector2(44, 44)

[node name="Level" type="Node2D"]

[node name="Floor" type="StaticBody2D" parent="."]
position = Vector2(470, 420)

[node name="Shape" type="CollisionShape2D" parent="Floor"]
shape = SubResource("Floor")

[node name="Ground" type="Polygon2D" parent="Floor"]
polygon = PackedVector2Array(-420,-24,420,-24,420,24,-420,24)
color = Color(0.19,0.42,0.87,1)

[node name="Player" type="CharacterBody2D" parent="."]
position = Vector2(220, 200)
script = SubResource("Controller")

[node name="Shape" type="CollisionShape2D" parent="Player"]
shape = SubResource("Player")

[node name="Sprite" type="Polygon2D" parent="Player"]
polygon = PackedVector2Array(-22,-22,22,-22,22,22,-22,22)
color = Color(0.26,0.92,0.73,1)
)SCENE";

const char *walk_scene = R"SCENE([sub_resource type="GDScript" id="Controller"]
script/source = "extends CharacterBody3D

func _physics_process(delta):
	rotate_y(Input.get_axis(\"ui_right\", \"ui_left\") * delta * 2.1)
	var motion = basis.z * Input.get_axis(\"ui_up\", \"ui_down\") * 5.0
	velocity = Vector3(motion.x, velocity.y - delta * 19.0, motion.z)
	move_and_slide()
	if position.y < -10:
		position = Vector3(0, 1, 4)
		velocity = Vector3.ZERO
"

[sub_resource type="CapsuleShape3D" id="Body"]
[sub_resource type="CapsuleMesh" id="Suit"]
[sub_resource type="BoxShape3D" id="FloorShape"]
size = Vector3(30, 1, 30)
[sub_resource type="BoxMesh" id="FloorMesh"]
size = Vector3(30, 1, 30)
[sub_resource type="BoxMesh" id="Target"]

[node name="Stage" type="Node3D"]
[node name="Sun" type="DirectionalLight3D" parent="."]
rotation = Vector3(-0.8, -0.5, 0)
shadow_enabled = true
[node name="Floor" type="StaticBody3D" parent="."]
position = Vector3(0, -0.5, 0)
[node name="Shape" type="CollisionShape3D" parent="Floor"]
shape = SubResource("FloorShape")
[node name="Surface" type="MeshInstance3D" parent="Floor"]
mesh = SubResource("FloorMesh")
[node name="Landmark" type="MeshInstance3D" parent="."]
position = Vector3(0, 1, -4)
rotation = Vector3(0.7, 0.2, 0.7)
mesh = SubResource("Target")
[node name="Player" type="CharacterBody3D" parent="."]
position = Vector3(0, 1, 4)
script = SubResource("Controller")
[node name="Shape" type="CollisionShape3D" parent="Player"]
shape = SubResource("Body")
[node name="Avatar" type="MeshInstance3D" parent="Player"]
mesh = SubResource("Suit")
visible = @visible@
[node name="Camera" type="Camera3D" parent="Player"]
position = @eye@
rotation = Vector3(-0.15, 0, 0)
current = true
)SCENE";

const char *motion_scene = R"SCENE([sub_resource type="Animation" id="Take"]
resource_name = "Take"
length = 4.0
loop_mode = 1
tracks/0/type = "value"
tracks/0/path = NodePath("@subject@:position")
tracks/0/keys = {"times": PackedFloat32Array(0,2,4), "transitions": PackedFloat32Array(1,1,1), "values": [@keys@], "update": 0}

[sub_resource type="AnimationLibrary" id="Library"]
_data = {&"Take": SubResource("Take")}

@stage@
[node name="AnimationPlayer" type="AnimationPlayer" parent="."]
libraries = {&"": SubResource("Library")}
autoplay = "Take"
)SCENE";

const char *cutout = R"SCENE([node name="Animation" type="Node2D"]
[node name="Diamond" type="Polygon2D" parent="."]
position = Vector2(220,300)
color = Color(0.27,0.92,0.8,1)
polygon = PackedVector2Array(-60,0,0,-75,60,0,0,75)
)SCENE";

const char *dolly = R"SCENE([sub_resource type="TorusMesh" id="Orbit"]
[node name="Set" type="Node3D"]
[node name="Orbit" type="MeshInstance3D" parent="."]
mesh = SubResource("Orbit")
rotation = Vector3(0.8, 0.4, 0.3)
[node name="Key" type="DirectionalLight3D" parent="."]
rotation = Vector3(-0.8, -0.5, 0)
[node name="Dolly" type="Camera3D" parent="."]
position = Vector3(0,0,6)
current = true
)SCENE";
} // namespace

Error ProjectOperations::write_template(const String &p_folder, int p_template) {
	Ref<DirAccess> folder = DirAccess::open(p_folder);
	if (folder.is_null()) {
		return ERR_CANT_OPEN;
	}
	for (const String &name : { String("Main.tscn"), String("project.godot"), String("icon.svg"), String(".editorconfig") }) {
		if (folder->file_exists(name) || folder->dir_exists(name) || folder->is_link(name)) {
			return ERR_ALREADY_EXISTS;
		}
	}
	String text = "[gd_scene format=3]\n\n";
	switch (p_template) {
		case 0:
			text += "[node name=\"World\" type=\"Node2D\"]\n";
			break;
		case 1:
			text += "[node name=\"World\" type=\"Node3D\"]\n";
			break;
		case 2:
			text += platformer_scene;
			break;
		case 3:
		case 4: {
			text += String(walk_scene).replace("@visible@", p_template == 4 ? "true" : "false").replace("@eye@", p_template == 4 ? "Vector3(0,1.8,5)" : "Vector3(0,0.65,0)");
		} break;
		case 5:
		case 6: {
			text += String(motion_scene).replace("@stage@", p_template == 5 ? cutout : dolly).replace("@subject@", p_template == 5 ? "Diamond" : "Dolly").replace("@keys@", p_template == 5 ? "Vector2(220,300),Vector2(700,180),Vector2(220,300)" : "Vector3(0,0,6),Vector3(0,0,3.8),Vector3(0,0,6)");
		} break;
		default:
			return ERR_INVALID_PARAMETER;
	}
	Ref<FileAccess> scene = FileAccess::open(p_folder.path_join("Main.tscn"), FileAccess::WRITE);
	if (scene.is_null() || !scene->store_string(text)) {
		return ERR_FILE_CANT_WRITE;
	}
	scene->flush();
	return scene->get_error();
}
