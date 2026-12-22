# Split Engine

**Split Engine** is a game engine with an ImGui-based editor for creating 3D games and scenarios.

- **Repository:** [GitHub link](https://github.com/UPC-GameEngines-BCN-2026/SplitEngine)
- **Version:** 0.1-alpha

<img width="1366" height="727" alt="imagen" src="https://github.com/user-attachments/assets/e859aa2c-eaba-458b-819c-5efe63a6fcd8" />

## Controls

| Action | Control |
|---|---|
| Move camera | `W` / `A` / `S` / `D` |
| Move camera up | `Space` |
| Move camera down | `Shift` + `Alt`  |
| Move camera faster | Hold `Shift` |
| Look around | Hold Right Mouse Button + move mouse |
| Pan | Hold Middle Mouse Button + move mouse |
| Zoom | Mouse wheel |
| Orbit | `Alt` + Left Mouse Button |
| Focus on geometry | `F` |
| Move tool | `W` |
| Rotate tool | `E` |
| Scale tool | `R` |
| Show textures | `Alt` + `T` |
| Show textures + wireframe | `Alt` + `R` |
| Show wireframe | `Alt` + `W` |
| Show checker textures | `Alt` + `C` |
| Toggle grid | `Alt` + `G` |
| Toggle lights (not implemented) | `Alt` + `L` |
| Toggle projection mode | `Alt` + `P` |
| Snapping on transformation | `J` |
| Duplicate on translation (not implemented) | `Alt` | 
| Keep current selected objects while left clicking | `Ctrl` |
| Select on cascade (in hierarchy) | `Shift` |

## Editor features

- **Scene window:** View the loaded geometry and materials and apply transformations to game objects.
- **Console window:** View loading and initialization, warning and error logs.
- **Configuration window:** View FPS, system information, input information, and memory usage.
- **Hierarchy window:** View the scene's game object hierarchy, add or delete game objects, reorder and add children by dragging.
- **Inspector window:** Inspect and change component information, add, remove, enable or disable components for selected game objects.
- **Primitive shapes**: Use the hierarchy to add 2D and 3D primitive shapes and empty game objects.
- **Menu bar:** Use the top menu bar to exit, to toggle all available windows, and to get help and documentation.
- **Dragging and dropping:** Drag and drop fbx files and images to the Assets Manager to load them as models and textures.
- **Model debug tools**: Use the mesh inspector to display face and vertex normals. Use the material inspector to apply a checkers texture.
- **Inspector:** See and modify the components of a GameObject. The components available are: Camera, Material, Mesh, MeshRenderer, SpriteRenderer and Transform.
- **Mouse Picking:** Pick objects by clicking them from the scene. All the selected objects are highlighted when selected.
- **AABB and Frustum Culling:** All the objects that contain a mesh generate an AABB. The objects that are not visible by the camera can be discarded using the Frustum.
- **Octree:** Acceleration structure for mouse picking and frustum culling.
- **Library folder:** Custom formats for models, meshes and textures are saved on the Library folder.
- **Serialization:** Save and load the scene.
- **Start/Pause/Stop:** You can start the simulation and modify the scene after hitting start. After hitting stop the scene returns to the state it was before.
- **Gizmo:** Be able to modify the selected object/s transform (translation, rotation and scale) and that of its children.
- **Dragging objects:** Drag objects on the hierarchy to reorder them, and to parent or unparent them.
- **File manager/Asset manager:** Manage files and assets from a file manager. Open, add, delete, rename, copy and paste files. Import fbx files to engine format. Drag and drop any file to copy it into the current folder.
- **Scene grid:** The scene displays an infinite grid on the XZ plain, with minor cells (1 unit size) and major cells (10 units size).
- **Current camera:** Select the current camera being used for the game.
- **Theme selector:** Select and modify the theme used for the engine's UI.
- **Importing options:** Basic importing options for textures and models.

## Additional Features

Features added beyond the assignment requirements:

- **Wireframe:** Draws wireframe of the geometry of meshes. Used to highlight the model of the selected game objects.
- **Gizmo window:** Change the current transformation tool with the Gizmo window and the transformation mode (local, world).
- **Z-buffer:** Z-buffer is active from the scene window, obscuring objects depending on its distance to the camera.
- **Selection manager:** Select multiple objects, selection is shared between Hierarchy, Inspector and Scene.
- **Scene visualization settings:** Change the visualization setting of the whole scene from an upper button bar on the window.
- **Asset selector:** UI control to select assets for properties in the inspector.
- **Tag manager:** Configure tags for the game object, and assign them on the scene through the inspector.
- **Layer manager:** Configure layers for the game object, and assign them on the scene through the inspector.
- **Collision matrix:** Configure collisions between the configured layers. (No physical effect yet)
- **Object snapping:** Snapping to the translation of objects can be switched on and off and its value modified. There's also snapping for the rotation of objects.

### Known Bugs
- On some computers a png texture does not load at the start, you need to readd the texture again
- Some things saves a general path, does not affect on the functionality but we need to change it
- Erasing an fbx does not erase its .Model folder that is generated in assets folder with that fbx

## Team

| Member | GitHub |
|---|---|
| Daniel Martinez | [@06DaniM](https://github.com/06DaniM) |
| Oscar Jimenez | [@OscarJimenez25](https://github.com/OscarJimenez25) |
| Joel Marin | [@JoelMarin-upc](https://github.com/JoelMarin-upc) |
