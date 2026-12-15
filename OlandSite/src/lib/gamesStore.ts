import { promises as fs } from "fs";
import path from "path";
import type { GameCategory, GameEntry, GameIconType } from "./gameTypes";
import { GAMES_BUCKET, getSupabaseAdmin, isSupabaseConfigured } from "./supabase";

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

interface GameRow {
  id: string;
  title: string;
  author: string;
  version: string;
  category: GameCategory;
  tagline: string;
  description: string;
  controls: string;
  file_name: string;
  original_file_name: string;
  file_size: number;
  downloads: number;
  accent_color: string;
  icon_type: GameIconType;
  featured: boolean;
  created_at: string;
}

function rowToGameEntry(row: GameRow): GameEntry {
  return {
    id: row.id,
    title: row.title,
    author: row.author,
    version: row.version,
    category: row.category,
    tagline: row.tagline,
    description: row.description,
    controls: row.controls,
    fileName: row.file_name,
    originalFileName: row.original_file_name,
    fileSize: Number(row.file_size) || 0,
    downloads: Number(row.downloads) || 0,
    accentColor: row.accent_color,
    iconType: row.icon_type,
    featured: Boolean(row.featured),
    createdAt: row.created_at,
  };
}

function gameEntryToRow(entry: GameEntry): GameRow {
  return {
    id: entry.id,
    title: entry.title,
    author: entry.author,
    version: entry.version,
    category: entry.category,
    tagline: entry.tagline,
    description: entry.description,
    controls: entry.controls,
    file_name: entry.fileName,
    original_file_name: entry.originalFileName,
    file_size: entry.fileSize,
    downloads: entry.downloads,
    accent_color: entry.accentColor,
    icon_type: entry.iconType,
    featured: entry.featured,
    created_at: entry.createdAt,
  };
}

export function getContentTypeForFile(fileName: string): string {
  const ext = path.extname(fileName).toLowerCase();
  if (ext === ".zip") return "application/zip";
  if (ext === ".bin") return "application/octet-stream";
  return "text/plain; charset=utf-8";
}

export function slugify(input: string): string {
  return input
    .toLowerCase()
    .replace(/[^a-z0-9]+/g, "-")
    .replace(/^-+|-+$/g, "")
    .slice(0, 48);
}

// --- Local filesystem fallback (used when Supabase env vars are not set) ---

async function ensureLocalStorage(): Promise<void> {
  await fs.mkdir(UPLOADS_DIR, { recursive: true });
}

function getLocalUploadFilePath(fileName: string): string {
  const safeName = path.basename(fileName);
  return path.join(UPLOADS_DIR, safeName);
}

async function readLocalGames(): Promise<GameEntry[]> {
  await ensureLocalStorage();
  try {
    const raw = await fs.readFile(GAMES_FILE, "utf8");
    const parsed = JSON.parse(raw);
    return Array.isArray(parsed) ? (parsed as GameEntry[]) : [];
  } catch {
    return [];
  }
}

async function writeLocalGames(games: GameEntry[]): Promise<void> {
  await ensureLocalStorage();
  await fs.writeFile(GAMES_FILE, JSON.stringify(games, null, 2), "utf8");
}

// --- Unified data access layer (Supabase primary, local JSON fallback) ---

export async function readGames(): Promise<GameEntry[]> {
  if (!isSupabaseConfigured()) {
    return readLocalGames();
  }

  const supabase = getSupabaseAdmin();
  const { data, error } = await supabase
    .from("games")
    .select("*")
    .order("created_at", { ascending: false });

  if (error) {
    console.error("Supabase readGames error:", error.message);
    throw new Error(`Failed to load games from Supabase: ${error.message}`);
  }

  return ((data ?? []) as GameRow[]).map(rowToGameEntry);
}

export async function createGame(
  entry: GameEntry,
  fileBytes: Buffer
): Promise<GameEntry> {
  if (!isSupabaseConfigured()) {
    await ensureLocalStorage();
    await fs.writeFile(getLocalUploadFilePath(entry.fileName), fileBytes);
    const games = await readLocalGames();
    games.unshift(entry);
    await writeLocalGames(games);
    return entry;
  }

  const supabase = getSupabaseAdmin();
  const contentType = getContentTypeForFile(entry.originalFileName);

  const { error: uploadError } = await supabase.storage
    .from(GAMES_BUCKET)
    .upload(entry.fileName, fileBytes, {
      contentType,
      upsert: false,
    });

  if (uploadError) {
    throw new Error(`Storage upload failed: ${uploadError.message}`);
  }

  const { data, error: insertError } = await supabase
    .from("games")
    .insert(gameEntryToRow(entry))
    .select("*")
    .single();

  if (insertError) {
    // Clean up orphaned storage object if DB insert fails
    await supabase.storage.from(GAMES_BUCKET).remove([entry.fileName]);
    throw new Error(`Database insert failed: ${insertError.message}`);
  }

  return rowToGameEntry(data as GameRow);
}

export type DownloadGameResult =
  | { status: "ok"; game: GameEntry; buffer: Buffer; contentType: string }
  | { status: "not_found" }
  | { status: "file_missing" };

export async function downloadGameFile(id: string): Promise<DownloadGameResult> {
  if (!isSupabaseConfigured()) {
    const games = await readLocalGames();
    const idx = games.findIndex((g) => g.id === id);
    if (idx === -1) {
      return { status: "not_found" };
    }

    const game = games[idx];
    try {
      const buffer = await fs.readFile(getLocalUploadFilePath(game.fileName));
      const updatedGame: GameEntry = {
        ...game,
        downloads: (game.downloads || 0) + 1,
      };
      games[idx] = updatedGame;
      await writeLocalGames(games);

      return {
        status: "ok",
        game: updatedGame,
        buffer,
        contentType: getContentTypeForFile(game.originalFileName),
      };
    } catch {
      return { status: "file_missing" };
    }
  }

  const supabase = getSupabaseAdmin();
  const { data: row, error: fetchError } = await supabase
    .from("games")
    .select("*")
    .eq("id", id)
    .maybeSingle();

  if (fetchError) {
    throw new Error(`Failed to fetch game metadata: ${fetchError.message}`);
  }
  if (!row) {
    return { status: "not_found" };
  }

  const game = rowToGameEntry(row as GameRow);
  const { data: fileBlob, error: downloadError } = await supabase.storage
    .from(GAMES_BUCKET)
    .download(game.fileName);

  if (downloadError || !fileBlob) {
    console.error("Supabase storage download error:", downloadError?.message);
    return { status: "file_missing" };
  }

  const buffer = Buffer.from(await fileBlob.arrayBuffer());

  // Increment download counter atomically via RPC, falling back to a direct update
  let downloads = (game.downloads || 0) + 1;
  const { data: rpcCount, error: rpcError } = await supabase.rpc(
    "increment_game_downloads",
    { target_game_id: id }
  );

  if (!rpcError && typeof rpcCount === "number") {
    downloads = rpcCount;
  } else {
    await supabase.from("games").update({ downloads }).eq("id", id);
  }

  return {
    status: "ok",
    game: { ...game, downloads },
    buffer,
    contentType: getContentTypeForFile(game.originalFileName),
  };
}
