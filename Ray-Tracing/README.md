# Ray tracing in Moer-lite

The mesh intersection code builds a bounding volume hierarchy (BVH) over the triangles. Each inner node sorts primitives along a selected axis and splits the range at its midpoint. A leaf holds up to 64 primitives. The traversal uses the ray direction to decide which child to visit first.

1. [Triangle.cpp](src/FunctionLayer/Shape/Triangle.cpp) sets up geometry and intersects rays with individual triangles.
2. [AABB.cpp](src/FunctionLayer/Acceleration/AABB.cpp) tests rays against axis-aligned bounding boxes.
3. [BVH.cpp](src/FunctionLayer/Acceleration/BVH.cpp) builds the hierarchy and traverses it.

## Reproduce the setup

Use a clean checkout of [NJUCG/Moer-lite at the course revision](https://github.com/NJUCG/Moer-lite/tree/c3bc3917c98bac47728a66e3c5879dd87a4d2566). From this folder, run the following in a POSIX shell.

```sh
git clone https://github.com/NJUCG/Moer-lite.git ../Moer-lite
git -C ../Moer-lite checkout c3bc3917c98bac47728a66e3c5879dd87a4d2566
git -C ../Moer-lite submodule update --init --recursive
cp -R src/FunctionLayer/. ../Moer-lite/src/FunctionLayer/
```

Build the modified checkout following the framework's instructions. Start with `examples/lab1-test0` for mesh intersections and `examples/cornell-box` for a full scene. The [render images](renders/) are from the original coursework.
