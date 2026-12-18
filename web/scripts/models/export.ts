// Build the glTF document (named nodes, one material per slot) and run the optimising passes.
import { Document, NodeIO, type Material } from "@gltf-transform/core";
import { KHRMeshQuantization } from "@gltf-transform/extensions";
import { dedup, prune, quantize, weld } from "@gltf-transform/functions";

export interface OutMesh {
  name: string;
  material: string;
  positions: Float32Array<ArrayBuffer>;
  normals: Float32Array<ArrayBuffer>;
  uvs?: Float32Array<ArrayBuffer>;
  indices?: Uint16Array<ArrayBuffer>;
}

/** Triangles in a mesh, indexed or not. */
export const triangleCount = (m: OutMesh): number => (m.indices ? m.indices.length : m.positions.length / 3) / 3;

const BASE: Record<string, [number, number, number, number]> = {
  glass: [0.02, 0.02, 0.03, 1], screen: [0, 0, 0, 1], mask: [0, 0, 0, 1], interior: [0.01, 0.01, 0.01, 1],
  "key-a": [0.9, 0.75, 0.1, 1], "key-b": [0.1, 0.35, 0.85, 1], power: [0.85, 0.12, 0.1, 1],
};

export async function buildGlb(meshes: OutMesh[]): Promise<Uint8Array> {
  const doc = new Document();
  const buffer = doc.createBuffer();
  const scene = doc.createScene("device");
  const materials = new Map<string, Material>();
  for (const m of meshes) {
    if (!materials.has(m.material)) {
      materials.set(m.material, doc.createMaterial(m.material).setBaseColorFactor(BASE[m.material] ?? [0.8, 0.8, 0.8, 1]));
    }
    const acc = (type: "VEC3" | "VEC2", array: Float32Array<ArrayBuffer>) => doc.createAccessor().setType(type).setArray(array).setBuffer(buffer);
    const prim = doc.createPrimitive()
      .setAttribute("POSITION", acc("VEC3", m.positions))
      .setAttribute("NORMAL", acc("VEC3", m.normals))
      .setMaterial(materials.get(m.material)!);
    if (m.uvs) prim.setAttribute("TEXCOORD_0", acc("VEC2", m.uvs));
    if (m.indices) prim.setIndices(doc.createAccessor().setType("SCALAR").setArray(m.indices).setBuffer(buffer));
    const mesh = doc.createMesh(m.name).addPrimitive(prim);
    scene.addChild(doc.createNode(m.name).setMesh(mesh));
  }
  await doc.transform(weld(), dedup({ keepUniqueNames: true }), prune({ keepAttributes: true }), quantize());
  return new NodeIO().registerExtensions([KHRMeshQuantization]).writeBinary(doc);
}
