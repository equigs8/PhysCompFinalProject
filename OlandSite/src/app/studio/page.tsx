import type { Metadata } from "next";
import SpriteStudioClient from "@/components/SpriteStudioClient";

export const metadata: Metadata = {
  title: "Öland Sprite Studio — Pixel Editor & Game Scaffolder",
  description:
    "Draw 16×16 menu icons and sprites or drop any image to export RGB565 PROGMEM C++ headers and complete Öland game scaffolds.",
};

export default function StudioPage() {
  return <SpriteStudioClient />;
}
