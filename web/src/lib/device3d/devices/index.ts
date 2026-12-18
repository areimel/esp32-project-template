import type { DeviceLook } from "../types";
import { stopwatch } from "./stopwatch";

/** To add a device: create devices/<id>.ts exporting a DeviceLook and list it here. */
export const devices: Record<string, DeviceLook> = Object.fromEntries([stopwatch].map((d) => [d.id, d]));

export const DEVICE_IDS = Object.keys(devices);

export function deviceFor(id: string): DeviceLook {
  const device = devices[id];
  if (!device) throw new Error(`No 3D device "${id}"; known: ${DEVICE_IDS.join(", ")}`);
  return device;
}
