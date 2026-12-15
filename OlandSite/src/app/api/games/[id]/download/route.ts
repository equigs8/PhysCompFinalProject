import { NextRequest, NextResponse } from "next/server";
import { downloadGameFile } from "@/lib/gamesStore";

export const runtime = "nodejs";
export const dynamic = "force-dynamic";

export async function GET(
  _request: NextRequest,
  context: { params: Promise<{ id: string }> }
) {
  try {
    const { id } = await context.params;
    const result = await downloadGameFile(id);

    if (result.status === "not_found") {
      return NextResponse.json({ error: "Game not found." }, { status: 404 });
    }

    if (result.status === "file_missing") {
      return NextResponse.json(
        { error: "Game package file is missing on server." },
        { status: 404 }
      );
    }

    const { game, buffer, contentType } = result;
    const downloadName = game.originalFileName.replace(/[^a-zA-Z0-9._-]/g, "_");

    return new NextResponse(new Uint8Array(buffer), {
      status: 200,
      headers: {
        "Content-Type": contentType,
        "Content-Disposition": `attachment; filename="${downloadName}"`,
        "Content-Length": String(buffer.length),
        "Cache-Control": "no-store",
      },
    });
  } catch (err) {
    console.error("Download error:", err);
    return NextResponse.json(
      { error: "Failed to download game. Please try again." },
      { status: 500 }
    );
  }
}
