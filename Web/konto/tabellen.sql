-- Konto von AETHERIA: Spielstaende je Mensch, fuer ein Supabase-Projekt (SQL Editor, einmal ausfuehren; ein zweites Mal schadet nicht).
-- Niemand liest oder schreibt die Tabellen direkt. Alles geht durch fuenf Funktionen, die nur die Zeilen des angemeldeten Kontos anfassen.
create schema if not exists aetheria;
revoke all on schema aetheria from public, anon, authenticated;

create table if not exists aetheria.staende (
	wem uuid not null references auth.users (id) on delete cascade,
	id text not null check (id ~ '^[A-Za-z0-9_-]{6,64}$'),
	platz text not null check (platz ~ '^(auto|schnell|platz[1-8])$'),
	nr bigint generated always as identity,
	eltern text, zeit bigint not null, geraet text, sha text, name text, kern text, lauf text, karte jsonb,
	text text not null check (octet_length(text) between 1 and 400000),
	kam timestamptz not null default now(),
	check (coalesce(octet_length(eltern), 0) <= 64 and coalesce(octet_length(geraet), 0) <= 200 and coalesce(octet_length(sha), 0) <= 128 and coalesce(octet_length(name), 0) <= 200 and coalesce(octet_length(kern), 0) <= 200 and coalesce(octet_length(lauf), 0) <= 64),
	check (coalesce(octet_length(karte::text), 0) <= 8000),
	primary key (wem, id)
);
create index if not exists staende_platz on aetheria.staende (wem, platz, nr desc);
create table if not exists aetheria.koepfe (
	wem uuid not null, platz text not null, id text not null,
	primary key (wem, platz), foreign key (wem, id) references aetheria.staende (wem, id) on delete cascade
);
alter table aetheria.staende enable row level security;
alter table aetheria.koepfe enable row level security;
revoke all on all tables in schema aetheria from public, anon, authenticated;

create or replace function aetheria.wer() returns uuid language plpgsql stable set search_path = '' as $$
declare ich uuid := auth.uid();
begin if ich is null then raise exception 'nicht angemeldet' using errcode = '42501'; end if; return ich; end $$;

create or replace function aetheria.kopf(s aetheria.staende) returns jsonb language sql immutable set search_path = '' as $$
	select pg_catalog.jsonb_build_object('platz', s.platz, 'id', s.id, 'eltern', s.eltern, 'zeit', s.zeit, 'geraet', s.geraet, 'sha', s.sha, 'karte', s.karte, 'name', s.name, 'kern', s.kern, 'lauf', s.lauf)
$$;

-- Ein Kopf je Platz
create or replace function aetheria.liste() returns jsonb language sql stable security definer set search_path = '' as $$
	select coalesce(pg_catalog.jsonb_agg(aetheria.kopf(s) order by k.platz), '[]'::jsonb) from aetheria.koepfe k join aetheria.staende s on s.wem = k.wem and s.id = k.id where k.wem = aetheria.wer()
$$;

create or replace function aetheria.verlauf(platz text) returns jsonb language sql stable security definer set search_path = '' as $$
	select coalesce(pg_catalog.jsonb_agg(aetheria.kopf(s) order by s.nr desc), '[]'::jsonb) from aetheria.staende s where s.wem = aetheria.wer() and s.platz = verlauf.platz
$$;

create or replace function aetheria.herunterladen(kennung text) returns jsonb language sql stable security definer set search_path = '' as $$
	select aetheria.kopf(s) || pg_catalog.jsonb_build_object('text', s.text) from aetheria.staende s where s.wem = aetheria.wer() and s.id = kennung
$$;

-- Tauscht den Kopf eines Platzes in einem Schritt, wenn er noch der erwartete ist. Ohne id wird der Platz geraeumt.
-- Antwort: { "gut": true } oder { "art": "zusammenstoss" | "voll" | "kaputt" }. Dieselbe id ein zweites Mal ist kein Fehler (die Antwort ging unterwegs verloren).
create or replace function aetheria.hochladen(stand jsonb, erwartet text) returns jsonb language plpgsql security definer set search_path = '' as $$
declare ich uuid := aetheria.wer(); p text := stand ->> 'platz'; neu text := stand ->> 'id'; da text;
begin
	if p is null or p !~ '^(auto|schnell|platz[1-8])$' then return '{"art":"kaputt"}'; end if;
	perform pg_catalog.pg_advisory_xact_lock(pg_catalog.hashtextextended(ich::text, 7)); -- zwei Geraete desselben Kontos nacheinander
	select k.id into da from aetheria.koepfe k where k.wem = ich and k.platz = p;
	if neu is not null and da = neu then return '{"gut":true}'; end if;
	if da is distinct from erwartet then return '{"art":"zusammenstoss"}'; end if;
	if neu is null then delete from aetheria.koepfe k where k.wem = ich and k.platz = p; return '{"gut":true}'; end if;
	if octet_length(stand ->> 'text') > 400000 then return '{"art":"voll"}'; end if;
	if exists (select 1 from aetheria.koepfe k where k.wem = ich and k.id = neu) then return '{"art":"kaputt"}'; end if; -- dieselbe Kennung liegt schon auf einem anderen Platz
	insert into aetheria.staende as s (wem, id, platz, eltern, zeit, geraet, sha, name, kern, lauf, karte, text)
		values (ich, neu, p, erwartet, coalesce((stand ->> 'zeit')::numeric::bigint, 0), stand ->> 'geraet', stand ->> 'sha', stand ->> 'name', stand ->> 'kern', stand ->> 'lauf', stand -> 'karte', stand ->> 'text')
		on conflict (wem, id) do update set platz = excluded.platz, eltern = excluded.eltern, zeit = excluded.zeit, geraet = excluded.geraet, sha = excluded.sha, name = excluded.name, kern = excluded.kern, lauf = excluded.lauf, karte = excluded.karte, text = excluded.text, kam = now();
	insert into aetheria.koepfe (wem, platz, id) values (ich, p, neu) on conflict (wem, platz) do update set id = excluded.id;
	delete from aetheria.staende s where s.wem = ich and s.platz = p and s.id <> neu -- der Kopf und die vier davor bleiben
		and s.nr not in (select a.nr from aetheria.staende a where a.wem = ich and a.platz = p and a.id <> neu order by a.nr desc limit 4);
	return '{"gut":true}';
exception when check_violation or not_null_violation or invalid_text_representation or numeric_value_out_of_range then return '{"art":"kaputt"}';
end $$;

-- Loescht die Staende und danach das Konto selbst
create or replace function aetheria.konto_loeschen() returns jsonb language plpgsql security definer set search_path = '' as $$
declare ich uuid := aetheria.wer();
begin delete from aetheria.staende s where s.wem = ich; delete from auth.users u where u.id = ich; return '{"gut":true}'; end $$;

revoke all on all functions in schema aetheria from public, anon, authenticated;
grant usage on schema aetheria to authenticated;
grant execute on function aetheria.liste(), aetheria.verlauf(text), aetheria.herunterladen(text), aetheria.hochladen(jsonb, text), aetheria.konto_loeschen() to authenticated;

-- Was von aussen erreichbar ist (Schema public): duenne Huellen ohne eigene Rechte
create or replace function public.aetheria_liste() returns jsonb language sql stable set search_path = '' as $$ select aetheria.liste() $$;
create or replace function public.aetheria_verlauf(platz text) returns jsonb language sql stable set search_path = '' as $$ select aetheria.verlauf(platz) $$;
create or replace function public.aetheria_herunterladen(kennung text) returns jsonb language sql stable set search_path = '' as $$ select aetheria.herunterladen(kennung) $$;
create or replace function public.aetheria_hochladen(stand jsonb, erwartet text) returns jsonb language sql set search_path = '' as $$ select aetheria.hochladen(stand, erwartet) $$;
create or replace function public.aetheria_konto_loeschen() returns jsonb language sql set search_path = '' as $$ select aetheria.konto_loeschen() $$;
revoke all on function public.aetheria_liste(), public.aetheria_verlauf(text), public.aetheria_herunterladen(text), public.aetheria_hochladen(jsonb, text), public.aetheria_konto_loeschen() from public, anon;
grant execute on function public.aetheria_liste(), public.aetheria_verlauf(text), public.aetheria_herunterladen(text), public.aetheria_hochladen(jsonb, text), public.aetheria_konto_loeschen() to authenticated;

-- Bremse fuer neue Konten (Web/konto/neu.js): hoechstens fuenf je Netzadresse und 300 insgesamt in einer Stunde. Gemerkt wird nur eine Pruefsumme, nach einem Tag ist sie fort. Nur der Server darf fragen
create table if not exists aetheria.neue (woher text not null check (octet_length(woher) between 1 and 64), wann timestamptz not null default now());
create index if not exists neue_wann on aetheria.neue (wann);
alter table aetheria.neue enable row level security;
revoke all on aetheria.neue from public, anon, authenticated;
create or replace function public.aetheria_konto_frei(woher text) returns boolean language plpgsql security definer set search_path = '' as $$
begin
	perform pg_catalog.pg_advisory_xact_lock(7707); delete from aetheria.neue n where n.wann < now() - interval '1 day';
	if (select count(*) from aetheria.neue n where n.wann > now() - interval '1 hour') >= 300 or (select count(*) from aetheria.neue n where n.woher = aetheria_konto_frei.woher and n.wann > now() - interval '1 hour') >= 5 then return false; end if;
	insert into aetheria.neue (woher) values (aetheria_konto_frei.woher); return true;
end $$;
revoke all on function public.aetheria_konto_frei(text) from public, anon, authenticated;
grant execute on function public.aetheria_konto_frei(text) to service_role;
