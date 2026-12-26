# NJU Rendering

Two experiments in how a renderer decides which surfaces are visible, from tracing individual rays to looking up a depth map.

| Project | Implementation | Start here |
| --- | --- | --- |
| [Ray tracing](Ray-Tracing/) | C++ · Moer-lite | [BVH construction and traversal](Ray-Tracing/src/FunctionLayer/Acceleration/BVH.cpp) |
| [Shadow mapping](Shadow-Mapping/) | C# and HLSL · Unity URP | [Renderer feature](Shadow-Mapping/Assets/Scripts/ShadowmapGeneration.cs) |
| [Volumetric clouds](https://github.com/Khali-Wang/Unity-Volumetric-Cloud-Rendering) | Unity | Separate repository with the cloud project |

## Renders

| Torus | Cornell box |
| :---: | :---: |
| ![Torus render](Ray-Tracing/renders/torus.png) | ![Cornell box render](Ray-Tracing/renders/cornell.png) |

The two folders contain course implementations with setup instructions for their respective frameworks.
