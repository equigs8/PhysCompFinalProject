import { NextRequest, NextResponse } from "next/server";
import path from "path";
import crypto from "crypto";
import {
  ALLOWED_EXTENSIONS,
  GameCategory,
  GameEntry,
  GameIconType,
  MAX_UPLOAD_BYTES,
  createGame,
  readGames,
  slugify,
} from "@/lib/gamesStore";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";

const VALID_CATEGORIES = new Set<GameCategory>([
  "Arcade",
  "RPG",
  "Puzzle",
  "Strategy",
  "Action",
  "Community",
]);

const VALID_ICONS = new Set<GameIconType>([
  "dungeon",
  "spaceship",
  "snake",
  "chess",
  "monster",
  "grid",
  "cartridge",
]);

export async function GET(request: NextRequest) {
  try {
    const games = await readGames();
    const { searchParams } = new URL(request.url);
    const category = searchParams.get("category");
    const query = searchParams.get("q")?.trim().toLowerCase();

    let filtered = games;
    if (category && category !== "All") {
      filtered = filtered.filter((g) => g.category === category);
    }
    if (query) {
      filtered = filtered.filter(
        (g) =>
          g.title.toLowerCase().includes(query) ||
          g.author.toLowerCase().includes(query) ||
          g.tagline.toLowerCase().includes(query) ||
          g.description.toLowerCase().includes(query)
      );
    }

    return NextResponse.json({ games: filtered });
  } catch (err) {
    console.error("Failed to fetch games:", err);
    return NextResponse.json(
      { error: "Failed to load games. Please try again." },
      { status: 500 }
    );
  }
}

export async function POST(request: NextRequest) {
  try {
    const formData = await request.formData();

    const title = String(formData.get("title") ?? "").trim();
    const author = String(formData.get("author") ?? "").trim() || "Anonymous Maker";
    const version = String(formData.get("version") ?? "").trim() || "1.0.0";
    const rawCategory = String(formData.get("category") ?? "Community").trim() as GameCategory;
    const tagline = String(formData.get("tagline") ?? "").trim();
    const description = String(formData.get("description") ?? "").trim();
    const controls =
      String(formData.get("controls") ?? "").trim() ||
      "D-Pad: Move · A: Action · B: Back · HOME: Menu";
    const rawIcon = String(formData.get("iconType") ?? "cartridge").trim() as GameIconType;
    const accentColor = String(formData.get("accentColor") ?? "#ff6b00").trim();
    const file = formData.get("file");

    if (!title || title.length < 2 || title.length > 64) {
      return NextResponse.json(
        { error: "Please provide a game title between 2 and 64 characters." },
        { status: 400 }
      );
    }

    if (!tagline || tagline.length < 4 || tagline.length > 140) {
      return NextResponse.json(
        { error: "Please provide a short tagline (4–140 characters)." },
        { status: 400 }
      );
    }

    if (!(file instanceof File) || file.size === 0) {
      return NextResponse.json(
        { error: "Please attach a game package (.zip, .h, .cpp, .ino, or .bin)." },
        { status: 400 }
      );
    }

    if (file.size > MAX_UPLOAD_BYTES) {
      return NextResponse.json(
        { error: "File is too large. Maximum allowed upload size is 10 MB." },
        { status: 400 }
      );
    }

    const ext = path.extname(file.name).toLowerCase();
    if (!ALLOWED_EXTENSIONS.has(ext)) {
      return NextResponse.json(
        {
          error: `Unsupported file type "${ext || "unknown"}". Allowed formats: .zip, .h, .hpp, .cpp, .c, .ino, .bin.`,
        },
        { status: 400 }
      );
    }

    const baseSlug = slugify(title) || "oland-game";
    const suffix = crypto.randomBytes(3).toString("hex");
    const id = `${baseSlug}-${suffix}`;
    const storedFileName = `${id}${ext}`;

    const bytes = Buffer.from(await file.arrayBuffer());

    const category: GameCategory = VALID_CATEGORIES.has(rawCategory)
      ? rawCategory
      : "Community";
    const iconType: GameIconType = VALID_ICONS.has(rawIcon)
      ? rawIcon
      : "cartridge";
    const safeColor = /^#[0-9a-fA-F]{6}$/.test(accentColor)
      ? accentColor
      : "#ff6b00";

    const entry: GameEntry = {
      id,
      title,
      author: author.slice(0, 48),
      version: version.slice(0, 20),
      category,
      tagline,
      description: description || tagline,
      controls: controls.slice(0, 140),
      fileName: storedFileName,
      originalFileName: path.basename(file.name),
      fileSize: bytes.length,
      downloads: 0,
      accentColor: safeColor,
      iconType,
      featured: false,
      createdAt: new Date().toISOString(),
    };

    const created = await createGame(entry, bytes);

    return NextResponse.json({ game: created }, { status: 201 });
  } catch (err) {
    console.error("Upload error:", err);
    return NextResponse.json(
      { error: "Failed to upload game. Please try again." },
      { status: 500 }
    );
  }
}
