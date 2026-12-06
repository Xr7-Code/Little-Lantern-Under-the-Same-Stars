# Roadmap

## Implementiert (Version 0.1 – vertikaler Schnitt)

- [x] Chunk-Welt (16x64x16 Großblöcke, `VoxelBlock2x2x2` mit 8 Sub-Blöcken, `mesh_dirty`, create/destroy)
- [x] Deterministische fBm-Terrain-Generierung: Täler, Hügel, Berge, Randkämme, Flüsse, Seen, Strände
- [x] Biome (Temperatur/Feuchtigkeit): Wiese, Laubwald, Kiefernwald, Schneelandschaft, Gebirge
- [x] Geologische Schichten inkl. Tiefenstein, Kies-/Lehm-/Moos-Patches, Schneekappen, Eis
- [x] Feste Bäume: Eiche, Kiefer, Birke, Apfelbaum mit Zell-Abstandskontrolle und Hangprüfung
- [x] Prozeduraler 8x8-Textur-Atlas (keine Binär-Assets) + 3x5-Font
- [x] Meshing mit Face-Culling; Großblock-Quads mit 8x8-UVs, Sub-Blöcke mit 4x4-Quadranten
- [x] Alpha-Scissoring für Laub und Deko-Blöcke; Wasser als separater Alpha-Pass
- [x] Licht: Sonnen-Spalten + Flood-Fill, Lichtquellen (Fackel, Laterne, Glut, Ofen)
- [x] Dual-Mode-Bauen/Abbauen (2x2x2 / 1x1x1) mit Kollisionsprüfung und Inventar-Fluss
- [x] Spielerphysik (Laufen, Sprint, Schleichen, Springen, Schwimmen, Flugmodus)
- [x] Fuchs-Begleiter mit Zuständen (Folgen, Sitzen, Schlafen, Spielen, Schutz, Hunger) + Füttern
- [x] Waldwächter mit Agitation durch Kahlschlag und Zurückdrängen
- [x] Wetter-Zustandsmaschine (Klar/Bedeckt/Regen/Schneefall) mit Crossfade, Nebel, Wind
- [x] Kälte-Vignette mit Wärmequellen und Schutz durch Dach
- [x] Prozedurale Musik mit Tag/Nacht- und Wetter-Crossfade, Regenrauschen, WAV-Export
- [x] HUD: Hotbar, Modus-/Zeitanzeige, Hinweise; Headless-Testsuite + CI

## Nächste Schritte

1. **Speichern/Laden** – Chunk-Diffs serialisieren (`saves/`), Spawnpunkt über Schlafsack
2. **Möbel & Dachformen** – Nicht-Würfel-Meshes (Schrägdach, First, Ecken), Sofa-Verbindungslogik,
   Sitz-Kamera, Türen/Falltüren mit Öffnungsanimation
3. **Rucksack-Inventar & Erkundungskarte** – Rucksack-Overlay mit sortierten Items, Karten-Canvas
   der nur besuchte Chunks aufdeckt
4. **Crafting** – Werkbank-Rezepte intuitiv (Baum-Browser statt Rezeptliste), Werkzeuge in 3 Stufen
   (Holz/Feldstein → Eisen → Stahl/Bronze) mit Abbau-Geschwindigkeiten
5. **Mehr Tiere** – Hasen, Schafe, Ziegen, Hühner, Singvögel, Enten, Bachfische, Hirsche mit
   einfachen Verhaltensbäumen
6. **Sound-Backend** – echte Wiedergabe (ALSA/SDL/miniaudio) über die existierende Synthese-Schicht
7. **Partikel & Atmosphäre** – Regen-/Schneeflocken, Atemhauch bei Kälte, Glühwürmchen in Nächten
8. **Performance** – Greedy Meshing, Chunk-Mesh-Worker-Thread, Frustum-Culling
9. **Waldwächter-Feinschliff** – Reaktionsstufen, Nachpflanz-Mechanik (Setzlinge/Eicheln), Ritualorte
10. **Steam-/Release-Feinschliff** – Settings-Menü, Tastenbelegung, Fenstermodi, Lokalisierung
