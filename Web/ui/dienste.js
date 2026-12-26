// Dienste ausserhalb des Spiels. Solange hier nichts eingetragen ist, sagen die Seiten offen, dass es noch keinen gibt, und zeigen keine Knoepfe ins Leere.
//   koop   { name, bereit(): bool, einladung(): Text zum Weitergeben oder '' }. Der Kern fuehrt das Protokoll (HostReq::Host, Join, Leave), der Dienst bringt nur die Leitungen
//   konto  ist Web/konto.js, eingerichtet mit richteEin(dienst)
import * as konto from '../konto.js';
const da = { koop: null };
export const koop = () => da.koop; export const setzeKoop = d => { da.koop = d; }; export const kontoDa = () => konto.eingerichtet();
