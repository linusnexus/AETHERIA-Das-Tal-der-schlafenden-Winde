// Szene hinter dem Bildpunkt. uv 0..1, bei gl_FragCoord: gl_FragCoord.xy * uGroesse.zw
float meter(float d) { return uTiefeK.x / (uTiefeK.y - d * uTiefeK.z); }             // Wert der Tiefenkarte -> Abstand entlang der Blickachse in m
float szene(vec2 uv) { return meter(textureLod(uTiefe, uv, 0.0).r); }
float szeneHier() { return meter(texelFetch(uTiefe, ivec2(gl_FragCoord.xy), 0).r); }
vec3 szenenOrt(vec2 uv) { return uAuge + strahl(uv) * szene(uv); }
vec3 szenenNormale(vec2 uv) { return oktUm(textureLod(uGeo, uv, 0.0).xy * 2.0 - 1.0); }
float abstand(vec3 ort) { return dot(ort - uAuge, uVorn); }                          // dieselbe Achse wie szene()
float weich(vec3 ort, float breite) { return clamp((szeneHier() - abstand(ort)) / breite, 0.0, 1.0); } // weiche Schnittkante
