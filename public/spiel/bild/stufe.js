// Mit welcher Stufe beginnt ein Geraet, das noch nichts gewaehlt hat? 0 leicht, 1 mittel, 2 hoch. karte: Name der Grafikkarte, wie ihn der Browser nennt. «hoch» nur, wo eine eigene, neuere Karte sicher ist:
// Zu viel verlangt heisst nicht nur Ruckeln, der Browser nimmt dem Spiel die Karte dann ganz weg
export function ersteStufe(karte, handy = false) {
	const ist = r => r.test(karte); if (ist(/swiftshader|llvmpipe|software|basic render/i)) return 0; if (handy) return ist(/apple|adreno \(tm\) [78]\d\d/i) ? 1 : 0;
	if (ist(/\brtx\b|radeon(\(tm\))? (rx|pro w[567]\d{3})|\barc(\(tm\))? [ab]\d{3}|apple m\d/i) || ist(/gtx (9[678]0|10[678]0|16\d0)/i)) return 2;
	return ist(/\bhd graphics|geforce (gt|[2-7]\d\dm?)\b|radeon(\(tm\))? (hd|r[57])\b|mali|adreno|powervr/i) ? 0 : 1;
}
