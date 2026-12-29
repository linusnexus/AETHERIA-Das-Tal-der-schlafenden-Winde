// Neues Konto ohne Bestaetigungsmail: Edge Function «konto-neu» im Supabase-Projekt (dort mit verify_jwt an). Der eingebaute Mailversand geht nur an das eigene Team, darum legt sie Konten gleich bestaetigt an.
// Dieselben Antworten wie /auth/v1/signup bei Fehlern (error_code), sonst { gut: true }; das Spiel meldet sich danach normal mit dem Passwort an. Der geheime Schluessel bleibt auf dem Server (Umgebung der Function).
const KOPF = { 'Access-Control-Allow-Origin': '*', 'Access-Control-Allow-Headers': 'apikey, content-type, authorization', 'Access-Control-Allow-Methods': 'POST', 'Cache-Control': 'no-store', 'Content-Type': 'application/json' };
const antwort = (status, d) => new Response(JSON.stringify(d), { status, headers: KOPF }), nein = (status, error_code) => antwort(status, { code: status, error_code });
/** env: { adresse, schluessel }; hole: wie fetch */
export async function neu(req, { adresse, schluessel }, hole = fetch) {
	if (req.method === 'OPTIONS') return new Response(null, { status: 204, headers: KOPF }); if (req.method !== 'POST') return nein(405, 'method');
	let b; try { const t = await req.text(); if (t.length > 2000) return nein(400, 'validation_failed'); b = JSON.parse(t); } catch { return nein(400, 'validation_failed'); }
	const email = typeof b?.email === 'string' ? b.email.trim().toLowerCase() : '', password = typeof b?.password === 'string' ? b.password : '';
	if (email.length > 254 || !/^[^@\s]+@[^@\s.]+(\.[^@\s.]+)+$/.test(email)) return nein(400, 'validation_failed'); if (password.length < 8 || new TextEncoder().encode(password).length > 72) return nein(422, 'weak_password');
	const kopf = { apikey: schluessel, Authorization: 'Bearer ' + schluessel, 'Content-Type': 'application/json' }, ruf = (weg, d) => hole(adresse + weg, { method: 'POST', headers: kopf, body: JSON.stringify(d) });
	// Bremse: Von der Netzadresse bleibt nur eine Pruefsumme mit Geheimnis, und die hoechstens einen Tag
	const netz = req.headers.get('cf-connecting-ip') ?? req.headers.get('x-forwarded-for')?.split(',').at(-1).trim() ?? '', summe = [...new Uint8Array(await crypto.subtle.digest('SHA-256', new TextEncoder().encode(schluessel + '|' + netz)))].slice(0, 16).map(x => x.toString(16).padStart(2, '0')).join('');
	const f = await ruf('/rest/v1/rpc/aetheria_konto_frei', { woher: summe }); if (!f.ok) return nein(503, 'bremse'); if (await f.json() !== true) return nein(429, 'over_request_rate_limit');
	const a = await ruf('/auth/v1/admin/users', { email, password, email_confirm: true }), d = await a.json().catch(() => null); if (a.ok && d?.id) return antwort(200, { gut: true });
	return nein(a.status >= 400 && a.status < 500 && ![401, 403].includes(a.status) ? a.status : 502, typeof d?.error_code === 'string' ? d.error_code : 'unexpected_failure');
}
if (globalThis.Deno?.serve) Deno.serve(req => neu(req, { adresse: Deno.env.get('SUPABASE_URL'), schluessel: Deno.env.get('SUPABASE_SERVICE_ROLE_KEY') }).catch(() => nein(502, 'unexpected_failure')));
