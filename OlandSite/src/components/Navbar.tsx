"use client";

import Link from "next/link";
import { usePathname } from "next/navigation";
import { useEffect, useState } from "react";
import { Menu, X, Upload } from "lucide-react";

const NAV_LINKS = [
  { href: "/", label: "Overview" },
  { href: "/assemble", label: "Assemble" },
  { href: "/program", label: "Program" },
  { href: "/studio", label: "Studio" },
  { href: "/games", label: "Games" },
];

export default function Navbar() {
  const pathname = usePathname();
  const [mobileOpen, setMobileOpen] = useState(false);
  const [scrolled, setScrolled] = useState(false);

  useEffect(() => {
    const onScroll = () => {
      setScrolled(window.scrollY > 16);
    };
    onScroll();
    window.addEventListener("scroll", onScroll, { passive: true });
    return () => window.removeEventListener("scroll", onScroll);
  }, []);

  // Assemble and Games open with a bright orange hero, so dark ink reads crisply when transparent
  const isOrangeHero =
    pathname.startsWith("/assemble") || pathname.startsWith("/games");
  const isFilled = scrolled || mobileOpen;
  const useDarkText = !isFilled && isOrangeHero;

  return (
    <header
      className={`fixed top-0 left-0 right-0 z-50 transition-all duration-200 ${
        isFilled
          ? "bg-[#232220]/95 backdrop-blur-md text-white border-b border-white/10 shadow-sm"
          : useDarkText
            ? "bg-transparent text-[#1c1b18] border-b border-transparent"
            : "bg-transparent text-white border-b border-transparent"
      }`}
    >
      <div className="max-w-6xl mx-auto px-5 sm:px-8 h-16 flex items-center justify-between">
        {/* Brand mark */}
        <Link
          href="/"
          className="flex items-center gap-3 group"
          onClick={() => setMobileOpen(false)}
        >
          <span
            className={`w-9 h-6 rounded-md border-2 flex items-center justify-between px-1 shadow-sm group-hover:rotate-[-3deg] transition-transform ${
              useDarkText
                ? "bg-[#1c1b18] border-[#1c1b18]"
                : "bg-[#ff6b00] border-[#1c1b18]"
            }`}
            aria-hidden="true"
          >
            <span
              className={`w-1.5 h-1.5 rounded-[1px] ${
                useDarkText ? "bg-[#ff6b00]" : "bg-[#1c1b18]"
              }`}
            />
            <span
              className={`w-3.5 h-3.5 rounded-[2px] ${
                useDarkText ? "bg-white/90" : "bg-[#1c1b18]"
              }`}
            />
            <span className="flex flex-col gap-0.5">
              <span className="w-1 h-1 rounded-full bg-[#2554ff]" />
              <span
                className={`w-1 h-1 rounded-full ${
                  useDarkText ? "bg-[#ff6b00]" : "bg-[#1c1b18]"
                }`}
              />
            </span>
          </span>
          <span
            className={`text-xl font-black tracking-tight ${
              useDarkText ? "text-[#1c1b18]" : "text-white"
            }`}
          >
            öland
            <span className={useDarkText ? "text-white" : "text-[#ff6b00]"}>
              .
            </span>
          </span>
        </Link>

        {/* Desktop links */}
        <nav className="hidden md:flex items-center gap-1" aria-label="Primary">
          {NAV_LINKS.map((link) => {
            const active =
              link.href === "/"
                ? pathname === "/"
                : pathname.startsWith(link.href);

            let linkClass = "";
            if (useDarkText) {
              linkClass = active
                ? "bg-[#1c1b18]/15 text-[#1c1b18]"
                : "text-[#1c1b18]/80 hover:text-[#1c1b18] hover:bg-[#1c1b18]/10";
            } else {
              linkClass = active
                ? isFilled
                  ? "bg-white/15 text-[#ff852e]"
                  : "bg-black/20 text-white"
                : "text-white/85 hover:text-white hover:bg-white/10";
            }

            return (
              <Link
                key={link.href}
                href={link.href}
                className={`px-4 py-2 rounded-full text-sm font-semibold transition-all duration-200 hover:scale-[1.03] active:scale-[0.97] ${linkClass}`}
              >
                {link.label}
              </Link>
            );
          })}
        </nav>

        {/* Right CTA + Mobile Toggle */}
        <div className="flex items-center gap-3">
          <Link
            href="/games#upload"
            className="tactile-btn hidden sm:inline-flex items-center gap-2 px-4 py-2 rounded-full bg-[#2554ff] hover:bg-[#1a43e0] text-white text-sm font-bold shadow-sm"
          >
            <Upload className="w-4 h-4" />
            Upload Game
          </Link>

          <button
            type="button"
            onClick={() => setMobileOpen((prev) => !prev)}
            className={`md:hidden p-2 rounded-lg transition-colors ${
              useDarkText
                ? "text-[#1c1b18] hover:bg-black/10"
                : "text-white/90 hover:bg-white/10"
            }`}
            aria-label="Toggle menu"
          >
            {mobileOpen ? (
              <X className="w-5 h-5" />
            ) : (
              <Menu className="w-5 h-5" />
            )}
          </button>
        </div>
      </div>

      {/* Mobile drawer */}
      {mobileOpen && (
        <div className="md:hidden bg-[#232220] border-t border-white/10 px-5 py-4 space-y-1">
          {NAV_LINKS.map((link) => {
            const active =
              link.href === "/"
                ? pathname === "/"
                : pathname.startsWith(link.href);
            return (
              <Link
                key={link.href}
                href={link.href}
                onClick={() => setMobileOpen(false)}
                className={`block px-4 py-2.5 rounded-xl text-base font-semibold ${
                  active
                    ? "bg-white/15 text-[#ff852e]"
                    : "text-white/85 hover:bg-white/10"
                }`}
              >
                {link.label}
              </Link>
            );
          })}
          <Link
            href="/games#upload"
            onClick={() => setMobileOpen(false)}
            className="mt-2 flex items-center justify-center gap-2 w-full px-4 py-2.5 rounded-full bg-[#2554ff] text-white text-sm font-bold"
          >
            <Upload className="w-4 h-4" />
            Upload Game
          </Link>
        </div>
      )}
    </header>
  );
}
