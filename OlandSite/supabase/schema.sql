-- Öland Games Hub — Supabase Database & Storage Setup
-- Run this entire script once in your Supabase project's SQL Editor.

-- 1. Games metadata table
create table if not exists public.games (
  id text primary key,
  title text not null,
  author text not null default 'Anonymous Maker',
  version text not null default '1.0.0',
  category text not null default 'Community'
    check (category in ('Arcade', 'RPG', 'Puzzle', 'Strategy', 'Action', 'Community')),
  tagline text not null,
  description text not null,
  controls text not null default 'D-Pad: Move · A: Action · B: Back · HOME: Menu',
  file_name text not null,
  original_file_name text not null,
  file_size bigint not null default 0,
  downloads integer not null default 0,
  accent_color text not null default '#ff6b00',
  icon_type text not null default 'cartridge'
    check (icon_type in ('dungeon', 'spaceship', 'snake', 'chess', 'monster', 'grid', 'cartridge')),
  featured boolean not null default false,
  created_at timestamptz not null default now()
);

create index if not exists games_created_at_idx on public.games (created_at desc);
create index if not exists games_category_idx on public.games (category);

-- 2. Table Privileges & Row Level Security
-- Reads are public; writes and storage uploads happen exclusively via the
-- Next.js server routes using SUPABASE_SERVICE_ROLE_KEY after validation.
grant usage on schema public to anon, authenticated, service_role;
grant select on table public.games to anon, authenticated;
grant all on table public.games to service_role;

alter table public.games enable row level security;

drop policy if exists "Public can read games" on public.games;
create policy "Public can read games"
  on public.games
  for select
  to anon, authenticated
  using (true);

-- 3. Atomic download counter RPC (service_role only)
create or replace function public.increment_game_downloads(target_game_id text)
returns integer
language plpgsql
security definer
set search_path = public
as $$
declare
  new_count integer;
begin
  update public.games
  set downloads = downloads + 1
  where id = target_game_id
  returning downloads into new_count;

  return coalesce(new_count, 0);
end;
$$;

revoke all on function public.increment_game_downloads(text) from public;
grant execute on function public.increment_game_downloads(text) to service_role;

-- 4. Private Storage bucket for game packages (.zip, .bin, .h, .cpp, .ino, etc.)
-- Downloads are served via /api/games/[id]/download so download counts increment
-- reliably and Web Serial flashing works without cross-origin CORS issues.
insert into storage.buckets (id, name, public, file_size_limit)
values ('game-files', 'game-files', false, 10485760)
on conflict (id) do update
  set file_size_limit = excluded.file_size_limit;
