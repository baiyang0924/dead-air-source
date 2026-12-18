Military Vehicles: free GLB models by vinish.dev
============================================================

Page: https://vinish.dev/free-3d-models/military-vehicles/
Licence: CC BY 4.0 (see LICENSE.txt). Credit lines: CREDITS.txt.

What is inside
--------------
- 4 GLB files (binary glTF 2.0), one model each, plus a preview image of each in previews/.
- Sizes are in metres (width x depth x height below). +Y is up, the front faces +Z, the origin is on the ground.
- The textures (colour and normal maps) are packed inside each GLB.
- Moving parts are separate nodes with their pivots at the joints or hinges. Their names are listed below.

Models
------
battle-tank.glb  Main Battle Tank (Tank): 23,852 triangles, 1.9 MB, 4.10 x 10.43 x 4.65 m
  A tracked main battle tank in desert tan, with linked tracks, road wheels, smoke launchers and a bustle rack. Turret and gun are separate nodes.
  Nodes: Hull, Turret, Gun

apc-8x8.glb  8x8 Armoured Carrier (Armoured vehicle): 19,894 triangles, 629 KB, 2.88 x 8.01 x 4.22 m
  An eight-wheeled armoured personnel carrier with a rear ramp and a remote weapon station. Turret, cannon and all eight wheels move.
  Nodes: Hull, Turret, Gun, Wheel_1R, Wheel_1L, Wheel_2R, Wheel_2L, Wheel_3R, Wheel_3L, Wheel_4R, Wheel_4L

mrap-4x4.glb  4x4 Patrol Vehicle (Armoured vehicle): 16,283 triangles, 739 KB, 3.12 x 7.50 x 4.62 m
  A mine-protected 4x4 patrol truck with a V-hull, armoured glass, a gunner's turret and a rear spare wheel. Turret, gun and wheels are nodes.
  Nodes: Hull, Turret, Gun, Wheel_FR, Wheel_FL, Wheel_BR, Wheel_BL

cargo-truck-6x6.glb  6x6 Cargo Truck (Truck): 24,159 triangles, 1009 KB, 3.02 x 8.70 x 3.24 m
  A six-wheeled army cargo truck with a bonnet, a ribbed steel bed and a canvas cover over hoops. All six wheels are separate nodes.
  Nodes: Truck, Wheel_FR, Wheel_FL, Wheel_MR, Wheel_ML, Wheel_BR, Wheel_BL


How to use
----------
three.js: GLTFLoader. Unity: the glTFast package (com.unity.cloud.gltfast). Godot 4: drop the .glb in the
FileSystem dock. Blender: File > Import > glTF 2.0, and export to FBX, OBJ or STL from there if you need to.

More free models: https://vinish.dev/free-3d-models/
