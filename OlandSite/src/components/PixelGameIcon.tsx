import type { GameIconType } from "@/lib/gameTypes";

interface PixelGameIconProps {
  type: GameIconType;
  accent?: string;
  size?: number;
}

export default function PixelGameIcon({
  type,
  accent = "#ff6b00",
  size = 56,
}: PixelGameIconProps) {
  return (
    <svg
      width={size}
      height={size}
      viewBox="0 0 16 16"
      className="pixel-art shrink-0"
      aria-hidden="true"
    >
      <rect width="16" height="16" rx="2" fill="#1e1d19" />
      {type === "dungeon" && (
        <>
          <rect x="2" y="2" width="12" height="12" fill="#2d2938" />
          <rect x="4" y="4" width="8" height="9" fill="#17151f" />
          <rect x="5" y="3" width="6" height="2" fill="#17151f" />
          {/* Torch flame */}
          <rect x="7" y="5" width="2" height="2" fill="#ffc600" />
          <rect x="7" y="4" width="1" height="1" fill="#ff7b00" />
          <rect x="7" y="7" width="2" height="4" fill="#9b6a3e" />
          {/* Stones */}
          <rect x="3" y="12" width="2" height="1" fill={accent} />
          <rect x="11" y="12" width="2" height="1" fill={accent} />
        </>
      )}

      {type === "spaceship" && (
        <>
          <rect x="2" y="3" width="1" height="1" fill="#ffffff" />
          <rect x="13" y="4" width="1" height="1" fill="#ffffff" />
          <rect x="4" y="12" width="1" height="1" fill="#ffffff" />
          {/* Ship */}
          <rect x="4" y="7" width="7" height="2" fill="#ffffff" />
          <rect x="11" y="7" width="2" height="2" fill={accent} />
          <rect x="5" y="5" width="3" height="2" fill="#cbd5e1" />
          <rect x="5" y="9" width="3" height="2" fill="#cbd5e1" />
          {/* Thruster */}
          <rect x="2" y="7" width="2" height="2" fill="#ffc600" />
          {/* Laser */}
          <rect x="14" y="7" width="1" height="2" fill="#ffc600" />
        </>
      )}

      {type === "snake" && (
        <>
          <rect x="3" y="4" width="2" height="2" fill="#22c55e" />
          <rect x="5" y="4" width="2" height="2" fill="#22c55e" />
          <rect x="7" y="4" width="2" height="2" fill="#4ade80" />
          <rect x="7" y="6" width="2" height="2" fill="#22c55e" />
          <rect x="7" y="8" width="2" height="2" fill="#4ade80" />
          <rect x="9" y="8" width="2" height="2" fill="#22c55e" />
          <rect x="11" y="8" width="2" height="2" fill="#86efac" />
          <rect x="12" y="8" width="1" height="1" fill="#1e1d19" />
          {/* Apple */}
          <rect x="4" y="10" width="2" height="2" fill="#ef4444" />
          <rect x="5" y="9" width="1" height="1" fill="#4ade80" />
        </>
      )}

      {type === "chess" && (
        <>
          {/* Board tint */}
          <rect x="2" y="12" width="3" height="2" fill="#44403c" />
          <rect x="8" y="12" width="3" height="2" fill="#44403c" />
          {/* Crown / King */}
          <rect x="7" y="2" width="2" height="3" fill="#ffc600" />
          <rect x="6" y="3" width="4" height="1" fill="#ffc600" />
          <rect x="5" y="5" width="6" height="2" fill="#faf9f5" />
          <rect x="6" y="7" width="4" height="3" fill="#faf9f5" />
          <rect x="4" y="10" width="8" height="2" fill="#e7e5e4" />
        </>
      )}

      {type === "monster" && (
        <>
          {/* Pokeball style */}
          <rect x="5" y="3" width="6" height="2" fill="#ef4444" />
          <rect x="3" y="5" width="10" height="3" fill="#ef4444" />
          <rect x="3" y="8" width="10" height="1" fill="#1e1d19" />
          <rect x="3" y="9" width="10" height="2" fill="#faf9f5" />
          <rect x="5" y="11" width="6" height="2" fill="#faf9f5" />
          <rect x="7" y="7" width="2" height="2" fill="#faf9f5" />
        </>
      )}

      {type === "grid" && (
        <>
          {/* Tic tac toe lines */}
          <rect x="6" y="2" width="1" height="12" fill="#a8a29e" />
          <rect x="10" y="2" width="1" height="12" fill="#a8a29e" />
          <rect x="2" y="6" width="12" height="1" fill="#a8a29e" />
          <rect x="2" y="10" width="12" height="1" fill="#a8a29e" />
          {/* X */}
          <rect x="3" y="3" width="1" height="1" fill="#ffc600" />
          <rect x="4" y="4" width="1" height="1" fill="#ffc600" />
          <rect x="4" y="3" width="1" height="1" fill="#ffc600" />
          <rect x="3" y="4" width="1" height="1" fill="#ffc600" />
          {/* O */}
          <rect x="11" y="11" width="3" height="3" fill={accent} />
          <rect x="12" y="12" width="1" height="1" fill="#1e1d19" />
          {/* X center */}
          <rect x="7" y="7" width="3" height="3" fill="#ffc600" />
          <rect x="8" y="8" width="1" height="1" fill="#1e1d19" />
        </>
      )}

      {type === "cartridge" && (
        <>
          <rect x="3" y="2" width="10" height="12" fill={accent} />
          <rect x="5" y="4" width="6" height="4" fill="#faf9f5" />
          <rect x="6" y="5" width="4" height="2" fill="#ffc600" />
          <rect x="4" y="10" width="8" height="1" fill="#1e1d19" />
          <rect x="5" y="12" width="2" height="1" fill="#1e1d19" />
          <rect x="9" y="12" width="2" height="1" fill="#1e1d19" />
        </>
      )}
    </svg>
  );
}
