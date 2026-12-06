# Little Lantern – Under the Same Stars
# Game Design Document (Referenz)

## 1. Kernvision, Stimmung & Identität
- Titel: Little Lantern – Under the Same Stars
- Genre: Ruhiges, atmosphärisches Low-Poly Voxel-Survival-, Bau- und Erkundungsspiel
- Sprache & Technik: C, chunk-basierte Weltverwaltung, deterministische Prozedural-Generierung,
  saubere Speicherverwaltung, modulare Systeme
- Stil: kompakte, dichte Welt; Low-Poly (ca. doppelt so fein wie klassisches Minecraft), ruhige
  Beleuchtung, einheitliche Texel-Dichte
- Thema: stille Reflexion über Zeit, Vergänglichkeit und das Leben selbst; keine vorgenerierten
  Ruinen – alles Gebaute entsteht durch den Spieler
- Dynamische Musik & Wetter (inspiriert von "To Zanarkand"): sanfte Klavier-/Streicherklänge,
  Crossfade bei Regen oder Schnee in ruhigere, leicht melancholische Variationen

## 2. Weltstruktur & Terrain
- Kein Insel-Szenario: abgeschlossenes Tal- und Bergland mit natürlichen Grenzen (Randberge)
- Generierungsbasis 2x2x2-Großblöcke: ein Großblock füllt beim Generieren alle 8 Sub-Blöcke
  mit demselben Material
- Mehrschichtiges 2D-Noise (fBm) für Höhenkarten; Wasserpegel, Flüsse, Seen
- Biome über Temperatur & Feuchtigkeit: Wiesen/Felder, Laubwälder, Kiefernwälder,
  Übergangshänge, verschneite Wälder/Berge
- Geologische Schichten: Biom-abhängige Oberschicht, Erde/Feldstein, tiefer Tiefenstein

## 3. Textursystem
- Einheitliche Seiten-Textur-Logik (+Y oben, -Y unten, +X/-X/+Z/-Z Seiten)
- Einheitliche Pixeldichte: Großblöcke 8x8 Pixel; Sub-Blöcke nutzen das passende 4x4-Viertel
  der 8x8-Seitentextur (auch bei neu freigelegten Innenflächen)
- Alpha Scissoring für Blätter (discard im Fragment-Shader, kein Alpha-Blending/Sortieren)

## 4. Bauen, Zerstören, Ausrichtung & Dächer
- Dual-Mode über das Mausrad: 2x2x2 (Grob) / 1x1x1 (Detail)
- Abbauen 2x2x2: alle 8 Sub-Blöcke auf Luft, Item ins Inventar, Chunk(s) mesh_dirty
- Abbauen 1x1x1: nur getroffener Sub-Block; Innenflächen mit 4x4-UV-Quadranten
- Bauen: füllt Zelle/Sub-Block sofern keine Kollision mit Spieler/Fuchs
- Automatische Ausrichtung zur Blickrichtung; Sofateile verbinden sich zu Mittel/Ecken/Armlehnen;
  Dachformen (Schrägdach, Ecken, First, Vordach) für Schindeln, Schiefer, Ziegel

## 5. Block-Katalog
- Natur & Gelände: Gras, Erde, Trampelpfad, Sand, Kies, Lehm, Feldstein, Tiefenstein, Moosstein,
  Schnee, Eis, Wasser
- Bauen & Struktur: Planken (Eiche/Kiefer/Birke), Fachwerk, Bruchstein, behauener Stein, Ziegel,
  Dachformen, Klarglas, Sprossenglas, Stoff/Teppich
- Funktion & Licht: Werkbank, Ofen, Truhe, Tür, Falltür, Zaun, Gartentor, Leiter, Fackeln,
  Laternen, Lampen, Glut
- Möbel & Schlafsack: Schlafsack/Heubett (frühe Nächte, Spawnpunkt), Holzbett, Stuhl, Hocker,
  Sessel, Sofa-Elemente, Tische, Regale

## 6. Bäume & Tierwelt
- Eiche (runde Krone, Eicheln), Kiefer/Tanne (Kegelform, Zapfen, Hochlagen), Birke (heller Stamm),
  Apfelbaum (Lichtungen, sichtbare Äpfel)
- Platzierung abstandskontrolliert auf passendem Untergrund und moderater Hangneigung
- Tiere: Rotfuchs, Schneefuchs, Hasen, Schafe, Ziegen, Hühner, Singvögel, Enten, Fische, Hirsche

## 7. Fuchs, Waldwächter & Spannung
- Fuchs: folgt dauerhaft, spielt/schläft eingerollt, sucht Schutz bei Regen, zeigt Hunger über
  Körpersprache (langsames Gehen, Fiepen, gesenkte Ohren) statt UI-Balken; fütterbar
- Waldwächter: friedliche Holz/Moos-Wesen mit Hirschschädel und leuchtenden Augen; werden bei
  Kahlschlag unruhig und drängen den Spieler zurück; Nachpflanzen beruhigt sie
- Spannung ohne Monster: Kälte/Schneestürme, Dunkelheit, Vorräte, Gleichgewicht des Waldes

## 8. Werkzeuge, UI, Rucksack & Karte
- 5 Werkzeuge über 3 Stufen: Axt, Spitzhacke, Schaufel, Meißel (1x1x1), Hammer (2x2x2/Ausrichtung)
- Intuitives Crafting ohne Rezept-Auswendiglernen
- Kälte-Vignette: frostige Randabdunklung, schwerfälligere Bewegung; Wärme durch Feuer, Laternen,
  geschlossene Räume, Heubett
- Rucksack-Inventar: ausgebreiteter Rucksack mit sortierten Items; Erkundungskarte füllt sich beim
  eigenen Erkunden

## 9. C-Architektur
- Module: world/chunk, terrain/trees, mesh/render, entities, audio
- Zentrale Structs: VoxelBlock2x2x2 (sub_materials[8], light_level, flags),
  WorldChunk (cx, cz, mesh_dirty, blocks[X][Y][Z]), PlayerState, FoxCompanion, ForestGuardian, WorldState
