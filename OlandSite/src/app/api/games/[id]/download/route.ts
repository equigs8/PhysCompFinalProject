import { NextRequest, NextResponse } from "next/server";
import { promises as fs } from "fs";
import path from "path";
import { getUploadFilePath, readGames, writeGames } from "@/lib/gamesStore";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";

export async function GET(
  _request: NextRequest,
  context: { params: Promise<{ id: string }> }
) {
  const { id } = await context.params;
  const games = await readGames();
  const idx = games.findIndex((g) => g.id === id);

  if (idx === -1) {
    return NextResponse.json({ error: "Game not found." }, { status: 404 });
  }

  const game = games[idx];
  const filePath = getUploadFilePath(game.fileName);

  try {
    const fileBuffer = await fs.readFile(filePath);

    games[idx] = {
      ...game,
      downloads: (game.downloads || 0) + 1,
    };
    await writeGames(games);

    const ext = path.extname(game.originalFileName).toLowerCase();
    const contentType =
      ext === ".zip"
        ? "application/zip"
        : ext === ".bin"
          ? "application/octet-stream"
          : "text/plain; charset=utf-8";

    const downloadName = game.originalFileName.replace(/[^a-zA-Z0-9._-]/g, "_");

    return new NextResponse(fileBuffer, {
      status: 200,
      headers: {
        "Content-Type": contentType,
        "Content-Disposition": `attachment; filename="${downloadName}"`,
        "Content-Length": String(fileBuffer.length),
        "Cache-Control": "no-store",
      },
    });
  } catch {
    return NextResponse.json(
      { error: "Game package file is missing on server." },
      { status: 404 }
    );
  }
}
