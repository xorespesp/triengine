# Triengine

**Triengine** is a general-purpose engine for real-time 3D visualization, written in C++17.

It's designed to be lightweight, with a minimal-dependency build, so it's easy to integrate into other projects. It uses [Eigen](https://eigen.tuxfamily.org/) for its vector and matrix types, which makes it a natural fit for projects built on Eigen.

---

## Gallery

<p align="center">
  <img src="docs/assets/gallery-lidar-drive.avif" width="100%" alt="Lidar sweeps of a city drive, with the labelled objects around the car as 3D boxes"><br>
  <em>Driving lidar playback with ground-truth 3D boxes</em>
</p>

<p align="center">
  <img src="docs/assets/gallery-v8-engine.avif" width="100%" alt="A V8 engine pulled apart while it runs, with transparent parts"><br>
  <em>Exploded view of a V8 engine block</em>
</p>

<p align="center">
  <img src="docs/assets/gallery-anatomy.avif" width="100%" alt="A motion capture recording of a walk played back on a human skeleton inside a transparent body, with its footprints, the paths of its ankles and the angles of its joints"><br>
  <em>Motion-captured gait on a biomechanical human model</em>
</p>

<p align="center">
  <img src="docs/assets/gallery-blackhole.avif" width="100%" alt="A black hole and the glowing disk of matter around it, whose far side gravity bends into view above and below the hole"><br>
  <em>Gravitational lensing of a black hole accretion disk</em>
</p>

---

## Key features

- Triangle mesh rendering
- Dynamic point cloud rendering
- Line set rendering
- Skeletal motion rendering
- Depth-tested 3D and screen-space 2D text rendering
- Point cloud color mapping
- Camera image display and 3D overlay
- Smoothed arcball and fly camera control, orthographic and pinhole projection
- Built-in GUI with window docking
- Offscreen rendering
- Inter-process rendering (Windows only; see [`triengine_interop`](#related-repositories))
- OBJ, PLY and BVH file loading

### Implementation details

- Hybrid deferred and forward rendering pipeline
- Order-independent transparency
- HDR rendering with tone mapping
- Phys-based bloom
- SMAA anti-aliasing
- Infinite ground grid
- Directional and point lighting, distance fog
- Batched per-object GPU data
- GPU resource management system with buffer pooling
- Build-time shader embedding
- Custom shader preprocessor
- Compile-time shader block marshalling with runtime layout verification
- Per-pass CPU and GPU frame profiler

---

## Building

> [!NOTE]
> Windows only for now. Linux support is planned.

Prerequisites:

- CMake 3.28+
- MSVC
- Ninja
- Python 3
- GL 4.6 graphics driver

Configure and build with the CMake preset:

```bash
cmake --preset win64-rel
cmake --build --preset win64-rel
```

---

## Related repositories

- [**triengine_interop**](https://github.com/xorespesp/triengine_interop): the interop layer behind inter-process rendering, shared by the renderer process and its client applications.

---

## License

Apache License 2.0. See [LICENSE](LICENSE).

Third-party assets under `resources/` keep their own licenses.
