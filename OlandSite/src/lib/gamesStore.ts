import { promises as fs } from "fs";
import path from "path";
import type { GameEntry } from "./gameTypes";

export type { GameCategory, GameEntry, GameIconType } from "./gameTypes";
export { formatBytes } from "./gameTypes";

const DATA_DIR = path.join(process.cwd(), "data");
const GAMES_FILE = path.join(DATA_DIR, "games.json");
const UPLOADS_DIR = path.join(DATA_DIR, "uploads");

export const ALLOWED_EXTENSIONS = new Set([
  ".zip",
  ".h",
  ".hpp",
  ".cpp",
  ".c",
  ".ino",
  ".bin",
]);

export const MAX_UPLOAD_BYTES = 10 * 1024 * 1024; // 10 MB

export async function ensureStorage(): Promise<void> {
  await fs.mkdir(UPLOADS_DIR, { recursive: true });
}

export async function readGames(): Promise<GameEntry[]> {
  await ensureStorage();
  try {
    const raw = await fs.readFile(GAMES_FILE, "utf8");
    const parsed = JSON.parse(raw);
    return Array.isArray(parsed) ? (parsed as GameEntry[]) : [];
  } catch {
    return [];
  }
}

export async function writeGames(games: GameEntry[]): Promise<void> {
  await ensureStorage();
  await fs.writeFile(GAMES_FILE, JSON.stringify(games, null, 2), "utf8");
}

export function getUploadFilePath(fileName: string): string {
  const safeName = path.basename(fileName);
  return path.join(UPLOADS_DIR, safeName);
}

export function slugify(input: string): string {
  return input
    .toLowerCase()
    .replace(/[^a-z0-9]+/g, "-")
    .replace(/^-+|-+$/g, "")
    .slice(0, 48);
}
