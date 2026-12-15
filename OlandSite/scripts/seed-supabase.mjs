import fs from "node:fs/promises";
import path from "node:path";
import { fileURLToPath } from "node:url";
import { createClient } from "@supabase/supabase-js";

const __dirname = path.dirname(fileURLToPath(import.meta.url));
const rootDir = path.resolve(__dirname, "..");

async function loadEnvFile(filePath) {
  try {
    const raw = await fs.readFile(filePath, "utf8");
    for (const line of raw.split(/\r?\n/)) {
      const trimmed = line.trim();
      if (!trimmed || trimmed.startsWith("#")) continue;
      const eqIdx = trimmed.indexOf("=");
      if (eqIdx === -1) continue;
      const key = trimmed.slice(0, eqIdx).trim();
      let value = trimmed.slice(eqIdx + 1).trim();
      if (
        (value.startsWith('"') && value.endsWith('"')) ||
        (value.startsWith("'") && value.endsWith("'"))
      ) {
        value = value.slice(1, -1);
      }
      if (!(key in process.env)) {
        process.env[key] = value;
      }
    }
  } catch {
    // Ignore missing env file
  }
}

function getContentType(fileName) {
  const ext = path.extname(fileName).toLowerCase();
  if (ext === ".zip") return "application/zip";
  if (ext === ".bin") return "application/octet-stream";
  return "text/plain; charset=utf-8";
}

async function main() {
  await loadEnvFile(path.join(rootDir, ".env.local"));
  await loadEnvFile(path.join(rootDir, ".env"));

  const rawUrl = process.env.NEXT_PUBLIC_SUPABASE_URL || process.env.SUPABASE_URL || "";
  const url = rawUrl.trim().replace(/\/rest\/v1\/?$/i, "").replace(/\/+$/, "");
  const serviceKey = (process.env.SUPABASE_SERVICE_ROLE_KEY || "").trim();
  const bucket = process.env.SUPABASE_GAMES_BUCKET || "game-files";

  if (!url || !serviceKey) {
    console.error(
      "Missing NEXT_PUBLIC_SUPABASE_URL (or SUPABASE_URL) and SUPABASE_SERVICE_ROLE_KEY.\n" +
        "Copy .env.example to .env.local and add your Supabase credentials first."
    );
    process.exit(1);
  }

  const supabase = createClient(url, serviceKey, {
    auth: { persistSession: false, autoRefreshToken: false },
  });

  const gamesJsonPath = path.join(rootDir, "data", "games.json");
  const uploadsDir = path.join(rootDir, "data", "uploads");
  const games = JSON.parse(await fs.readFile(gamesJsonPath, "utf8"));

  console.log(`Seeding ${games.length} built-in games into Supabase (bucket: "${bucket}")...`);

  for (const game of games) {
    const localFilePath = path.join(uploadsDir, path.basename(game.fileName));
    const fileBuffer = await fs.readFile(localFilePath);

    const { error: uploadError } = await supabase.storage
      .from(bucket)
      .upload(game.fileName, fileBuffer, {
        contentType: getContentType(game.originalFileName || game.fileName),
        upsert: true,
      });

    if (uploadError) {
      throw new Error(`Failed uploading "${game.fileName}": ${uploadError.message}`);
    }

    const row = {
      id: game.id,
      title: game.title,
      author: game.author,
      version: game.version,
      category: game.category,
      tagline: game.tagline,
      description: game.description,
      controls: game.controls,
      file_name: game.fileName,
      original_file_name: game.originalFileName,
      file_size: fileBuffer.length,
      downloads: game.downloads ?? 0,
      accent_color: game.accentColor,
      icon_type: game.iconType,
      featured: Boolean(game.featured),
      created_at: game.createdAt,
    };

    const { error: dbError } = await supabase
      .from("games")
      .upsert(row, { onConflict: "id" });

    if (dbError) {
      throw new Error(`Failed upserting "${game.id}": ${dbError.message}`);
    }

    console.log(`  ✓ ${game.title} (${game.fileName}, ${fileBuffer.length} bytes)`);
  }

  console.log("Done! All games are synced to Supabase.");
}

main().catch((err) => {
  console.error("Seed failed:", err);
  process.exit(1);
});
