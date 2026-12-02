
import { useMemo, useRef } from "react";
import { Canvas, useFrame } from "@react-three/fiber";
import * as THREE from "three";

// =====================================
// TYPES
// =====================================

type HydrationState =
  | "parched"
  | "neutral"
  | "well_hydrated";

type Props = {
  state: HydrationState;
};

// =====================================
// FACIAL EXPRESSION - MOUTH
// =====================================

function Mouth({ state }: Props) {
  const curve = useMemo(() => {
    let points: THREE.Vector3[];

    if (state === "parched") {
      // FROWN: center higher than corners
      points = [
        new THREE.Vector3(-0.28, -0.46, 0),
        new THREE.Vector3(-0.14, -0.37, 0),
        new THREE.Vector3(0, -0.34, 0),
        new THREE.Vector3(0.14, -0.37, 0),
        new THREE.Vector3(0.28, -0.46, 0),
      ];
    } else if (state === "neutral") {
      // STRAIGHT MOUTH
      points = [
        new THREE.Vector3(-0.23, -0.40, 0),
        new THREE.Vector3(0, -0.40, 0),
        new THREE.Vector3(0.23, -0.40, 0),
      ];
    } else {
      // SMILE: center lower than corners
      points = [
        new THREE.Vector3(-0.32, -0.34, 0),
        new THREE.Vector3(-0.16, -0.47, 0),
        new THREE.Vector3(0, -0.52, 0),
        new THREE.Vector3(0.16, -0.47, 0),
        new THREE.Vector3(0.32, -0.34, 0),
      ];
    }

    return new THREE.CatmullRomCurve3(points);
  }, [state]);

  return (
    <mesh position={[0, 0, 1.02]}>
      <tubeGeometry
        args={[curve, 40, 0.035, 10, false]}
      />
      <meshStandardMaterial color="#14213d" />
    </mesh>
  );
}



// =====================================
// 3D CHARACTER
// =====================================

function Character({ state }: Props) {
  const body = useRef<THREE.Group>(null);

  const leftArm = useRef<THREE.Group>(null);
  const rightArm = useRef<THREE.Group>(null);

  const leftEye = useRef<THREE.Mesh>(null);
  const rightEye = useRef<THREE.Mesh>(null);

  const sad = state === "parched";
  const happy = state === "well_hydrated";

  const color = sad
    ? "#93c5fd"
    : happy
    ? "#22d3ee"
    : "#38bdf8";

  // =====================================
  // ANIMATION
  // =====================================

  useFrame(({ clock }) => {
    const t = clock.elapsedTime;

    if (body.current) {
      const speed = sad
        ? 0.8
        : happy
        ? 3.2
        : 1.5;

      const amplitude = sad
        ? 0.025
        : happy
        ? 0.18
        : 0.06;

      // Vertical movement
      body.current.position.y =
        Math.sin(t * speed) * amplitude;

      // Side-to-side rotation
      body.current.rotation.z =
        Math.sin(t * speed * 0.6) *
        (happy ? 0.1 : 0.03);

      // Breathing animation
      const breathing =
        1 + Math.sin(t * 2) * 0.015;

      body.current.scale.set(
        breathing,
        sad
          ? 0.94 * breathing
          : breathing,
        breathing
      );
    }

    // Arm animations
    if (leftArm.current && rightArm.current) {
      if (sad) {
        // Arms drooping
        leftArm.current.rotation.z = -0.3;
        rightArm.current.rotation.z = 0.3;
      } else if (happy) {
        // Energetic waving
        leftArm.current.rotation.z =
          Math.sin(t * 5) * 0.6;

        rightArm.current.rotation.z =
          -Math.sin(t * 5) * 0.6;
      } else {
        // Relaxed arms
        leftArm.current.rotation.z =
          -0.15 + Math.sin(t * 1.5) * 0.05;

        rightArm.current.rotation.z =
          0.15 - Math.sin(t * 1.5) * 0.05;
      }
    }

    // Blinking
    const blink =
      Math.sin(t * 1.7) > 0.985
        ? 0.12
        : 1;

    if (leftEye.current) {
      leftEye.current.scale.y = blink;
    }

    if (rightEye.current) {
      rightEye.current.scale.y = blink;
    }
  });

  // =====================================
  // CHARACTER GEOMETRY
  // =====================================

  return (
    <group ref={body}>

      {/* WATER DROPLET BODY */}

      <mesh scale={[1, 1.1, 0.8]}>
        <sphereGeometry args={[1, 48, 48]} />

        <meshPhysicalMaterial
          color={color}
          roughness={0.18}
          metalness={0}
          clearcoat={1}
          clearcoatRoughness={0.1}
        />
      </mesh>

      {/* POINTED WATER DROP TOP */}

      <mesh position={[0, 1.05, 0]}>
        <coneGeometry args={[0.55, 1.1, 48]} />

        <meshPhysicalMaterial
          color={color}
          roughness={0.18}
          metalness={0}
          clearcoat={1}
        />
      </mesh>

      {/* LEFT EYE */}

      <mesh
        ref={leftEye}
        position={[-0.35, 0.15, 0.83]}
      >
        <sphereGeometry args={[0.11, 24, 24]} />
        <meshStandardMaterial color="#14213d" />
      </mesh>

      {/* RIGHT EYE */}

      <mesh
        ref={rightEye}
        position={[0.35, 0.15, 0.83]}
      >
        <sphereGeometry args={[0.11, 24, 24]} />
        <meshStandardMaterial color="#14213d" />
      </mesh>


      {/* CURVED MOUTH */}

      <Mouth state={state} />

      {/* LEFT ARM */}

      <group
        ref={leftArm}
        position={[-0.95, -0.3, 0]}
      >
        <mesh
          rotation={[0, 0, -0.6]}
          position={[-0.22, -0.2, 0]}
        >
          <capsuleGeometry
            args={[0.1, 0.45, 8, 16]}
          />
          <meshStandardMaterial color={color} />
        </mesh>

        {/* Left hand */}
        <mesh position={[-0.4, -0.4, 0]}>
          <sphereGeometry args={[0.15, 20, 20]} />
          <meshStandardMaterial color={color} />
        </mesh>
      </group>

      {/* RIGHT ARM */}

      <group
        ref={rightArm}
        position={[0.95, -0.3, 0]}
      >
        <mesh
          rotation={[0, 0, 0.6]}
          position={[0.22, -0.2, 0]}
        >
          <capsuleGeometry
            args={[0.1, 0.45, 8, 16]}
          />
          <meshStandardMaterial color={color} />
        </mesh>

        {/* Right hand */}
        <mesh position={[0.4, -0.4, 0]}>
          <sphereGeometry args={[0.15, 20, 20]} />
          <meshStandardMaterial color={color} />
        </mesh>
      </group>

      {/* FEET */}

      {[-1, 1].map((side) => (
        <mesh
          key={side}
          position={[
            side * 0.4,
            -1.2,
            0.2,
          ]}
          scale={[1.4, 0.55, 1]}
        >
          <sphereGeometry args={[0.2, 24, 24]} />
          <meshStandardMaterial color={color} />
        </mesh>
      ))}

    </group>
  );
}

// =====================================
// EXPORTED AVATAR COMPONENT
// =====================================

export default function HydrationAvatar3D({
  state,
}: Props) {
  return (
    <div
      style={{
        width: "100%",
        height: 330,
      }}
    >
      <Canvas
        camera={{
          position: [0, 0, 5],
          fov: 45,
        }}
      >
        <ambientLight intensity={1.5} />

        <directionalLight
          position={[3, 5, 5]}
          intensity={2}
        />

        <pointLight
          position={[-3, 2, 3]}
          intensity={1}
          color="#7dd3fc"
        />

        <Character state={state} />

      </Canvas>
    </div>
  );
}
