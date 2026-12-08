"use client";

import { useEffect, useRef, useState } from "react";
import * as THREE from "three";
import { OrbitControls } from "three/examples/jsm/controls/OrbitControls.js";
import { GLTFLoader } from "three/examples/jsm/loaders/GLTFLoader.js";
import { RoomEnvironment } from "three/examples/jsm/environments/RoomEnvironment.js";
import { Layers, RotateCcw, Eye, EyeOff, ZoomIn, ZoomOut } from "lucide-react";

type ShellFinishId = "orange" | "white" | "charcoal" | "satin";

interface ShellFinish {
  id: ShellFinishId;
  label: string;
  swatch: string;
  lidColor: number;
  bottomColor: number;
  doorColor: number;
  metalness: number;
  roughness: number;
}

const SHELL_FINISHES: ShellFinish[] = [
  {
    id: "orange",
    label: "Öland Orange",
    swatch: "#ff6b00",
    lidColor: 0xff6b00,
    bottomColor: 0xf46400,
    doorColor: 0xe85d00,
    metalness: 0.0,
    roughness: 0.78,
  },
  {
    id: "white",
    label: "Studio White",
    swatch: "#f2efe6",
    lidColor: 0xf4f1e8,
    bottomColor: 0xece8dd,
    doorColor: 0xe5e0d4,
    metalness: 0.0,
    roughness: 0.8,
  },
  {
    id: "charcoal",
    label: "Charcoal",
    swatch: "#2d2b26",
    lidColor: 0x33312c,
    bottomColor: 0x2a2824,
    doorColor: 0x24221f,
    metalness: 0.02,
    roughness: 0.76,
  },
  {
    id: "satin",
    label: "CAD Satin",
    swatch: "#b8bdc4",
    lidColor: 0xc5cad1,
    bottomColor: 0xb9bfc7,
    doorColor: 0xb0b6bf,
    metalness: 0.28,
    roughness: 0.56,
  },
];

interface LayerMeta {
  name: string;
  label: string;
  explodeZ: number;
  dotColor: string;
}

const LAYERS: LayerMeta[] = [
  { name: "Buttons", label: "Buttons & D-Pad", explodeZ: 5.0, dotColor: "#232220" },
  { name: "Lid", label: "Front Faceplate", explodeZ: 3.4, dotColor: "#ff6b00" },
  { name: "Display", label: "2.4″ TFT Display", explodeZ: 1.5, dotColor: "#2554ff" },
  { name: "PCB", label: "Custom PCB", explodeZ: 0.0, dotColor: "#2e7050" },
  { name: "Electronics", label: "ESP32-S3 & Parts", explodeZ: -0.35, dotColor: "#94a3b8" },
  { name: "Bottom", label: "Rear Shell", explodeZ: -2.8, dotColor: "#e55c00" },
  { name: "Door", label: "Battery Door", explodeZ: -5.0, dotColor: "#c44d00" },
];

interface OlandModelViewerProps {
  variant?: "hero" | "assemble";
  theme?: "slate" | "light" | "orange";
  defaultExploded?: number;
  heightClass?: string;
}

/**
 * Computes the camera distance needed so a bounding sphere of `radius`
 * never gets clipped horizontally or vertically at any orbit angle.
 */
function computeFitDistance(
  radius: number,
  fovDeg: number,
  aspect: number,
  padding = 1.24
): number {
  const vFovRad = THREE.MathUtils.degToRad(fovDeg);
  const halfVFov = vFovRad / 2;
  const halfHFov = Math.atan(Math.tan(halfVFov) * Math.max(aspect, 0.5));
  const distV = radius / Math.sin(halfVFov);
  const distH = radius / Math.sin(halfHFov);
  return Math.max(distV, distH) * padding;
}

export default function OlandModelViewer({
  variant = "hero",
  theme = "slate",
  defaultExploded = 0,
  heightClass,
}: OlandModelViewerProps) {
  const isAssemble = variant === "assemble";
  const initialExplode = isAssemble ? defaultExploded : 0;

  const mountRef = useRef<HTMLDivElement | null>(null);
  const layerObjectsRef = useRef<Record<string, THREE.Object3D>>({});
  const rootGroupRef = useRef<THREE.Group | null>(null);
  const explodeTargetRef = useRef<number>(initialExplode);
  const explodeCurrentRef = useRef<number>(initialExplode);
  const autoRotateRef = useRef<boolean>(!isAssemble);
  const cameraRef = useRef<THREE.PerspectiveCamera | null>(null);
  const controlsRef = useRef<OrbitControls | null>(null);
  const fitDistanceRef = useRef<number>(48);
  const sphereRadiusRef = useRef<number>(8.6);

  const [loading, setLoading] = useState(true);
  const [loadError, setLoadError] = useState<string | null>(null);
  const [explode, setExplode] = useState(initialExplode);
  const [finishId, setFinishId] = useState<ShellFinishId>("orange");
  const [hiddenLayers, setHiddenLayers] = useState<Record<string, boolean>>({});

  useEffect(() => {
    explodeTargetRef.current = isAssemble ? explode : 0;
  }, [explode, isAssemble]);

  useEffect(() => {
    const finish =
      SHELL_FINISHES.find((f) => f.id === finishId) ?? SHELL_FINISHES[0];
    const applyTo = (layerName: string, hex: number) => {
      const obj = layerObjectsRef.current[layerName];
      if (!obj) return;
      obj.traverse((child) => {
        if ((child as THREE.Mesh).isMesh) {
          const mat = (child as THREE.Mesh)
            .material as THREE.MeshStandardMaterial;
          if (mat && mat.color) {
            mat.color.setHex(hex);
            mat.metalness = finish.metalness;
            mat.roughness = finish.roughness;
            mat.needsUpdate = true;
          }
        }
      });
    };
    applyTo("Lid", finish.lidColor);
    applyTo("Bottom", finish.bottomColor);
    applyTo("Door", finish.doorColor);
  }, [finishId, loading]);

  useEffect(() => {
    if (!isAssemble) return;
    for (const layer of LAYERS) {
      const obj = layerObjectsRef.current[layer.name];
      if (obj) {
        obj.visible = !hiddenLayers[layer.name];
      }
    }
  }, [hiddenLayers, loading, isAssemble]);

  useEffect(() => {
    const container = mountRef.current;
    if (!container) return;

    const width = container.clientWidth || 800;
    const height = container.clientHeight || 560;
    const aspect = width / height;
    const FOV = 24;

    const scene = new THREE.Scene();

    const camera = new THREE.PerspectiveCamera(FOV, aspect, 0.1, 300);
    const defaultRadius = isAssemble ? 10.6 : 8.5;
    sphereRadiusRef.current = defaultRadius;
    const initialDist = computeFitDistance(
      defaultRadius,
      FOV,
      aspect,
      isAssemble ? 1.24 : 1.18
    );
    fitDistanceRef.current = initialDist;

    const heroDir = new THREE.Vector3(0.32, 0.1, 0.94).normalize();
    const assembleDir = new THREE.Vector3(0.58, 0.21, 0.79).normalize();
    const startDir = isAssemble ? assembleDir : heroDir;
    camera.position.copy(startDir.clone().multiplyScalar(initialDist));
    cameraRef.current = camera;

    const renderer = new THREE.WebGLRenderer({
      antialias: true,
      alpha: true,
      powerPreference: "high-performance",
    });
    renderer.setClearColor(0x000000, 0);
    renderer.setSize(width, height);
    renderer.setPixelRatio(Math.min(window.devicePixelRatio || 1, 2));
    renderer.toneMapping = THREE.NeutralToneMapping;
    renderer.toneMappingExposure = 1.02;
    renderer.outputColorSpace = THREE.SRGBColorSpace;
    container.appendChild(renderer.domElement);

    const pmrem = new THREE.PMREMGenerator(renderer);
    const envTex = pmrem.fromScene(new RoomEnvironment(), 0.06).texture;
    scene.environment = envTex;
    scene.environmentIntensity = 0.22;

    // Flat, even editorial product-shot lighting
    const ambient = new THREE.AmbientLight(0xffffff, 1.55);
    scene.add(ambient);

    const hemi = new THREE.HemisphereLight(0xffffff, 0xe8e4dc, 0.95);
    hemi.position.set(0, 20, 0);
    scene.add(hemi);

    const softKey = new THREE.DirectionalLight(0xffffff, 0.52);
    softKey.position.set(10, 14, 18);
    scene.add(softKey);

    const softFill = new THREE.DirectionalLight(0xfff8f2, 0.34);
    softFill.position.set(-12, -4, 14);
    scene.add(softFill);

    const backFill = new THREE.DirectionalLight(0xf3f6fa, 0.32);
    backFill.position.set(-6, 8, -16);
    scene.add(backFill);

    const controls = new OrbitControls(camera, renderer.domElement);
    controls.enableDamping = true;
    controls.dampingFactor = 0.07;
    controls.enablePan = false;
    controls.enableZoom = false;
    controls.minDistance = 22;
    controls.maxDistance = 85;
    controls.autoRotate = autoRotateRef.current;
    controls.autoRotateSpeed = 0.75;
    controls.target.set(0, 0, 0);
    controlsRef.current = controls;

    const onControlStart = () => {
      autoRotateRef.current = false;
      controls.autoRotate = false;
    };
    controls.addEventListener("start", onControlStart);

    const loader = new GLTFLoader();
    let disposed = false;

    loader.load(
      "/models/oland-assembly.glb",
      (gltf) => {
        if (disposed) return;
        const model = gltf.scene;
        const map: Record<string, THREE.Object3D> = {};

        const tuneMaterial = (
          obj: THREE.Object3D,
          opts: { roughness: number; metalness: number; color?: number }
        ) => {
          obj.traverse((child) => {
            if ((child as THREE.Mesh).isMesh) {
              const mat = (child as THREE.Mesh)
                .material as THREE.MeshStandardMaterial;
              if (mat) {
                mat.roughness = opts.roughness;
                mat.metalness = opts.metalness;
                if (opts.color !== undefined && mat.color) {
                  mat.color.setHex(opts.color);
                }
                mat.needsUpdate = true;
              }
            }
          });
        };

        for (const layer of LAYERS) {
          const obj = model.getObjectByName(layer.name);
          if (obj) {
            map[layer.name] = obj;
            obj.position.z = isAssemble
              ? layer.explodeZ * explodeCurrentRef.current
              : 0;
            if (layer.name === "Buttons") {
              tuneMaterial(obj, { roughness: 0.72, metalness: 0.02, color: 0x24221f });
            } else if (layer.name === "Display") {
              tuneMaterial(obj, { roughness: 0.32, metalness: 0.08, color: 0x181a20 });
            } else if (layer.name === "PCB") {
              tuneMaterial(obj, { roughness: 0.68, metalness: 0.04, color: 0x2d6b4e });
            } else if (layer.name === "Electronics") {
              tuneMaterial(obj, { roughness: 0.62, metalness: 0.14 });
            }
          }
        }

        // Compute exact bounding sphere to guarantee zero clipping
        const box = new THREE.Box3().setFromObject(model);
        const center = new THREE.Vector3();
        const sphere = new THREE.Sphere();
        box.getCenter(center);
        box.getBoundingSphere(sphere);

        // Center the model cleanly inside a wrapper group for gentle levitation
        model.position.sub(center);
        const wrapper = new THREE.Group();
        wrapper.add(model);
        rootGroupRef.current = wrapper;

        const effectiveRadius = isAssemble ? sphere.radius + 2.1 : sphere.radius;
        sphereRadiusRef.current = effectiveRadius;
        const curW = container.clientWidth || width;
        const curH = container.clientHeight || height;
        const exactDist = computeFitDistance(
          effectiveRadius,
          FOV,
          curW / curH,
          isAssemble ? 1.24 : 1.18
        );
        fitDistanceRef.current = exactDist;
        camera.position.copy(startDir.clone().multiplyScalar(exactDist));
        controls.update();

        layerObjectsRef.current = map;
        scene.add(wrapper);
        setLoading(false);
      },
      undefined,
      (err) => {
        console.error("Failed to load 3D model:", err);
        if (!disposed) {
          setLoadError("Could not load the 3D CAD assembly.");
          setLoading(false);
        }
      }
    );

    const onResize = () => {
      if (!container) return;
      const w = container.clientWidth || 800;
      const h = container.clientHeight || 560;
      const newAspect = w / h;
      camera.aspect = newAspect;
      camera.updateProjectionMatrix();
      renderer.setSize(w, h);

      // Keep model comfortably framed when viewport resizes
      const newFit = computeFitDistance(
        sphereRadiusRef.current,
        FOV,
        newAspect,
        isAssemble ? 1.24 : 1.18
      );
      fitDistanceRef.current = newFit;
      const dir = camera.position.clone().sub(controls.target).normalize();
      camera.position.copy(controls.target).add(dir.multiplyScalar(newFit));
      controls.update();
    };
    const resizeObs = new ResizeObserver(onResize);
    resizeObs.observe(container);

    const clock = new THREE.Clock();
    let rafId = 0;
    const animate = () => {
      rafId = requestAnimationFrame(animate);
      const elapsed = clock.getElapsedTime();

      // Subtle product-shot levitation on hero
      if (!isAssemble && rootGroupRef.current) {
        rootGroupRef.current.position.y = Math.sin(elapsed * 1.4) * 0.22;
      }

      if (isAssemble) {
        const target = explodeTargetRef.current;
        const current = explodeCurrentRef.current;
        if (Math.abs(target - current) > 0.0005) {
          const next = current + (target - current) * 0.12;
          explodeCurrentRef.current = next;
          for (const layer of LAYERS) {
            const obj = layerObjectsRef.current[layer.name];
            if (obj) {
              obj.position.z = layer.explodeZ * next;
            }
          }
        }
      }

      controls.update();
      renderer.render(scene, camera);
    };
    animate();

    return () => {
      disposed = true;
      cancelAnimationFrame(rafId);
      resizeObs.disconnect();
      controls.removeEventListener("start", onControlStart);
      controls.dispose();
      envTex.dispose();
      pmrem.dispose();
      renderer.dispose();
      if (renderer.domElement.parentNode === container) {
        container.removeChild(renderer.domElement);
      }
    };
  }, [isAssemble]);

  function setCameraPreset(preset: "front" | "angle" | "back") {
    const cam = cameraRef.current;
    const ctrl = controlsRef.current;
    if (!cam || !ctrl) return;
    ctrl.autoRotate = false;
    const d = fitDistanceRef.current;
    const dir =
      preset === "front"
        ? new THREE.Vector3(0, 0.02, 1)
        : preset === "back"
          ? new THREE.Vector3(-0.28, 0.09, -0.95)
          : new THREE.Vector3(0.58, 0.21, 0.79);
    dir.normalize();
    cam.position.copy(dir.multiplyScalar(d));
    ctrl.target.set(0, 0, 0);
    ctrl.update();
  }

  function nudgeZoom(factor: number) {
    const cam = cameraRef.current;
    const ctrl = controlsRef.current;
    if (!cam || !ctrl) return;
    const dir = cam.position.clone().sub(ctrl.target);
    const nextLen = THREE.MathUtils.clamp(dir.length() * factor, 24, 78);
    dir.setLength(nextLen);
    cam.position.copy(ctrl.target).add(dir);
    ctrl.update();
  }

  function resetView() {
    setExplode(defaultExploded);
    setHiddenLayers({});
    setCameraPreset("angle");
  }

  function toggleLayer(name: string) {
    setHiddenLayers((prev) => ({ ...prev, [name]: !prev[name] }));
  }

  const isLightTheme = theme === "light";
  const pillBase = isLightTheme
    ? "bg-[#232220]/8 hover:bg-[#232220]/14 text-[#232220]"
    : "bg-black/20 hover:bg-black/30 text-white";
  const mutedText = isLightTheme ? "text-[#232220]/60" : "text-white/75";
  const resolvedHeight =
    heightClass ??
    (isAssemble
      ? "h-[480px] sm:h-[600px]"
      : "h-[460px] sm:h-[580px] lg:h-[620px]");

  return (
    <div className="w-full">
      {/* Frameless Floating 3D Product Stage */}
      <div className={`relative w-full ${resolvedHeight}`}>
        {/* Soft diffuse product-shot ground shadow */}
        <div
          aria-hidden="true"
          className="pointer-events-none absolute bottom-5 left-1/2 -translate-x-1/2 w-[48%] max-w-[340px] h-10 rounded-full blur-2xl"
          style={{
            background: isLightTheme
              ? "radial-gradient(ellipse at center, rgba(28,27,24,0.14) 0%, rgba(28,27,24,0) 74%)"
              : "radial-gradient(ellipse at center, rgba(15,15,15,0.28) 0%, rgba(15,15,15,0) 74%)",
          }}
        />

        <div
          ref={mountRef}
          className={`relative z-10 w-full h-full cursor-grab active:cursor-grabbing transition-opacity duration-700 ${
            loading ? "opacity-0" : "opacity-100"
          }`}
          aria-label="Interactive 3D model of the Öland handheld"
        />

        {loading && (
          <div className="absolute inset-0 z-20 flex flex-col items-center justify-center pointer-events-none">
            <div
              className={`w-8 h-8 rounded-full border-3 animate-spin ${
                isLightTheme
                  ? "border-black/15 border-t-[#ff6b00]"
                  : "border-white/25 border-t-[#ff6b00]"
              }`}
            />
            <p
              className={`mt-3 text-xs font-mono uppercase tracking-widest ${mutedText}`}
            >
              Loading 3D Model...
            </p>
          </div>
        )}

        {loadError && (
          <div
            className={`absolute inset-0 flex items-center justify-center p-6 text-center text-sm ${mutedText}`}
          >
            {loadError}
          </div>
        )}
      </div>

      {/* Controls ONLY on Assemble page (Hero Overview stays pure product shot) */}
      {isAssemble && (
        <div className="mt-2 flex flex-col items-center gap-3.5">
          <div className="flex flex-wrap items-center justify-center gap-2.5 sm:gap-4">
            <div className="inline-flex items-center gap-2.5">
              <button
                type="button"
                onClick={() => setExplode((v) => (v > 0.5 ? 0 : 1))}
                className={`tactile-btn inline-flex items-center gap-1.5 px-3.5 py-1.5 rounded-full text-xs font-extrabold cursor-pointer transition-colors ${
                  explode > 0.05
                    ? "bg-[#ff6b00] text-white shadow-sm"
                    : pillBase
                }`}
              >
                <Layers className="w-3.5 h-3.5" />
                {explode > 0.5 ? "Reassemble" : "Explode"}
              </button>
              <input
                type="range"
                min={0}
                max={1}
                step={0.01}
                value={explode}
                onChange={(e) => setExplode(parseFloat(e.target.value))}
                aria-label="Exploded view amount"
                className="w-24 sm:w-28 accent-[#ff6b00] cursor-pointer"
              />
            </div>

            <div className="inline-flex items-center gap-1.5">
              {SHELL_FINISHES.map((finish) => (
                <button
                  key={finish.id}
                  type="button"
                  onClick={() => setFinishId(finish.id)}
                  title={finish.label}
                  aria-label={finish.label}
                  className={`w-5 h-5 rounded-full cursor-pointer transition-transform border-2 ${
                    finishId === finish.id
                      ? isLightTheme
                        ? "border-[#232220] scale-115"
                        : "border-white scale-115"
                      : "border-black/20 hover:scale-105"
                  }`}
                  style={{ backgroundColor: finish.swatch }}
                />
              ))}
            </div>

            <div className="inline-flex items-center gap-1">
              {(
                [
                  { id: "front", label: "Front" },
                  { id: "angle", label: "3/4" },
                  { id: "back", label: "Back" },
                ] as const
              ).map((p) => (
                <button
                  key={p.id}
                  type="button"
                  onClick={() => setCameraPreset(p.id)}
                  className={`px-2.5 py-1 rounded-full text-[11px] font-bold cursor-pointer transition-colors ${pillBase}`}
                >
                  {p.label}
                </button>
              ))}
              <button
                type="button"
                onClick={() => nudgeZoom(0.85)}
                title="Zoom in"
                aria-label="Zoom in"
                className={`p-1.5 rounded-full cursor-pointer transition-colors ${pillBase}`}
              >
                <ZoomIn className="w-3.5 h-3.5" />
              </button>
              <button
                type="button"
                onClick={() => nudgeZoom(1.18)}
                title="Zoom out"
                aria-label="Zoom out"
                className={`p-1.5 rounded-full cursor-pointer transition-colors ${pillBase}`}
              >
                <ZoomOut className="w-3.5 h-3.5" />
              </button>
              <button
                type="button"
                onClick={resetView}
                title="Reset view"
                aria-label="Reset view"
                className={`p-1.5 rounded-full cursor-pointer transition-colors ${pillBase}`}
              >
                <RotateCcw className="w-3.5 h-3.5" />
              </button>
            </div>
          </div>

          <div className="flex flex-wrap items-center justify-center gap-2 pt-1 max-w-3xl">
            {LAYERS.map((layer) => {
              const isHidden = !!hiddenLayers[layer.name];
              return (
                <button
                  key={layer.name}
                  type="button"
                  onClick={() => toggleLayer(layer.name)}
                  className={`inline-flex items-center gap-1.5 px-3 py-1 rounded-full text-xs font-bold transition-colors cursor-pointer ${
                    isHidden
                      ? isLightTheme
                        ? "bg-black/5 text-black/35 line-through"
                        : "bg-black/10 text-white/40 line-through"
                      : pillBase
                  }`}
                >
                  <span
                    className="w-2 h-2 rounded-full shrink-0"
                    style={{ backgroundColor: layer.dotColor }}
                  />
                  {layer.label}
                  {isHidden ? (
                    <EyeOff className="w-3 h-3 opacity-60" />
                  ) : (
                    <Eye className="w-3 h-3 opacity-60" />
                  )}
                </button>
              );
            })}
          </div>

          <p className={`text-xs font-medium ${mutedText}`}>
            Drag to orbit · Scrub Explode or toggle parts to inspect internals
          </p>
        </div>
      )}
    </div>
  );
}
