# Custom shadow map for Unity URP

The renderer feature draws visible opaque geometry into a 1024 × 1024 depth texture. A custom pass transforms vertices into light space. The Lit forward pass then compares the depth of each receiver with the stored depth.

- [ShadowmapGeneration.cs](Assets/Scripts/ShadowmapGeneration.cs) sets up the render target, light transform and draw call.
- [CustomShadowCaster.shaderpart](Integration/CustomShadowCaster.shaderpart) supplies the depth-only pass.
- [CustomShadow.hlsl](Assets/Shaders/CustomShadow.hlsl) maps world positions to the shadow texture and handles reversed depth.

## Try it

1. Create a disposable **Unity 2022.3** URP project using **Universal RP 14.0.9**. Open it once to resolve packages and close the editor.
2. Copy the complete `Library/PackageCache/com.unity.render-pipelines.universal@14.0.9` directory into the project as `Packages/com.unity.render-pipelines.universal`. Make the copy writable. Keep the package cache unchanged.
3. From this folder, run the installer with Python 3. The first invocation checks the package and previews the affected files. The second edits two embedded shaders and adds the assets.

```sh
python install.py /path/to/UnityProject
python install.py /path/to/UnityProject --apply
```

4. Reopen Unity. In the active **Universal Renderer Data**, select **Forward** rendering and add **Shadowmap Generation** as a renderer feature.
5. Add a plane at the origin and a cube at (0, 0.5, 0). Give both opaque URP/Lit materials. Add a directional light with shadows enabled and aim the camera at the cube. Inspect the **Shadowmap Generation** event in the Frame Debugger.

The orthographic light view is fixed in the C# pass. Its forward direction is approximately (−0.32, −0.77, 0.56). Moving the scene light alone will not rotate this projection. Camera culling can also omit off-screen casters. The installer was checked on a local copy of the shader sources. The Unity editor and GPU output still need a visual check.
