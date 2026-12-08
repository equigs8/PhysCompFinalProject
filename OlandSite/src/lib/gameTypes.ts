export type GameCategory =
  | "Arcade"
  | "RPG"
  | "Puzzle"
  | "Strategy"
  | "Action"
  | "Community";

export type GameIconType =
  | "dungeon"
  | "spaceship"
  | "snake"
  | "chess"
  | "monster"
  | "grid"
  | "cartridge";

export interface GameEntry {
  id: string;
  title: string;
  author: string;
  version: string;
  category: GameCategory;
  tagline: string;
  description: string;
  controls: string;
  fileName: string;
  originalFileName: string;
  fileSize: number;
  downloads: number;
  accentColor: string;
  iconType: GameIconType;
  featured: boolean;
  createdAt: string;
}

export function formatBytes(bytes: number): string {
  if (bytes < 1024) return `${bytes} B`;
  if (bytes < 1024 * 1024) return `${(bytes / 1024).toFixed(1)} KB`;
  return `${(bytes / (1024 * 1024)).toFixed(2)} MB`;
}
