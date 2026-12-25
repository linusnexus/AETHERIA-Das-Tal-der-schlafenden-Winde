// Grundfassung Lampen: die 24 naechsten von festen und bewegten Lichtern, ohne Raster, Raeume und Streulicht. Dieselben Texturen wie in ../lampen.js, denn der Shader ist fuer beide gleich.
import voll from '../lampen.js';
export default B => voll(B, true);
