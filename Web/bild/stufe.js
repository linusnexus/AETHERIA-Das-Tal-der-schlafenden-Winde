// Mit welcher Stufe beginnt ein Geraet, das noch nichts gewaehlt hat? 0 leicht, 1 mittel, 2 hoch, 3 voll. karte: Name der Grafikkarte, wie ihn der Browser nennt. «hoch» nur, wo eine eigene, neuere Karte sicher ist, «voll» nur, wo sie auch stark ist:
// Zu viel verlangt heisst nicht nur Ruckeln, der Browser nimmt dem Spiel die Karte dann ganz weg
export function ersteStufe(karte, handy = false) {
	const ist = r => r.test(karte); if (ist(/swiftshader|llvmpipe|software|basic render/i)) return 0; if (handy) return ist(/apple|adreno \(tm\) [78]\d\d/i) ? 1 : 0;
	if (ist(/\brtx (30[789]0|40[6789]0|50[6789]0)(?! laptop)|radeon(\(tm\))? rx (6[89]\d0|7[789]\d0|90[67]0)(?! ?[ms]\b)|apple m[2-9] (max|ultra)/i)) return 3;
	if (ist(/\brtx\b|radeon(\(tm\))? (rx|pro w[567]\d{3})|\barc(\(tm\))? [ab]\d{3}|apple m\d/i) || ist(/gtx (9[678]0|10[678]0|16\d0)/i)) return 2;
	return ist(/\bhd graphics|geforce (gt|[2-7]\d\dm?)\b|radeon(\(tm\))? (hd|r[57])\b|mali|adreno|powervr/i) ? 0 : 1;
}
