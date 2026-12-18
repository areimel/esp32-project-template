export interface LineupEntry {
  id: string;
  label: string;
  round?: boolean;
  /** Keep this board a flat screen even when it has a 3D model. */
  flat?: boolean;
}

/** WebGL contexts are scarce on phones; the hero never runs more than this. */
export const MAX_LIVE = 2;

/**
 * Splits the hero line-up. An entry is a 3D device when `has3d` knows its id
 * (and it is not opted out), up to `max` of them; the rest are flat screens.
 * Entries without a committed render (`hasScreen` false) are dropped.
 */
export function splitLineup(
  entries: readonly LineupEntry[],
  has3d: (id: string) => boolean,
  hasScreen: (id: string) => boolean,
  max = MAX_LIVE,
): { live: LineupEntry[]; flat: LineupEntry[] } {
  const live: LineupEntry[] = [];
  const flat: LineupEntry[] = [];
  for (const entry of entries) {
    if (!hasScreen(entry.id)) continue;
    (!entry.flat && has3d(entry.id) && live.length < max ? live : flat).push(entry);
  }
  return { live, flat };
}
