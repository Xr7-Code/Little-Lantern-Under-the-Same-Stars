# Little Lantern – Under the Same Stars

Ein ruhiges, atmosphärisches Low-Poly-Voxel-Survival-, Bau- und Erkundungsspiel – geschrieben in **C**.

*Abgeschlossenes Tal- und Bergland, prozedurale Biome, feste Bäume, ein kleiner Fuchs als Begleiter,
Waldwächter ohne Monster, Kälte-Vignette, Tag-/Nachtwechsel, Wetter mit dynamisch überblendeter Musik
und ein Dual-Mode-Bausystem (2x2x2 grob / 1x1x1 fein) mit einheitlichem 8x8/4x4-Textursystem.*

## Features (aktuelle Version)

- **Chunk-basierte Welt** (16x64x16 große Blöcke) mit deterministischer Prozedural-Generierung (fBm/Value-Noise)
- **2x2x2-Großblöcke mit 8 Sub-Blöcken** (`VoxelBlock2x2x2`), Dual-Mode-Bauen & Abbauen über das Mausrad
- **Terrain (realistisch)**: Domain-Warping für organische Bergzüge, geglättete Höhenfelder mit
  natürlichen Hängen, hangabhängige Materialien (Fels an Steilhängen, Sand an Ufern, Kies am Seegrund),
  Täler, Flüsse, Seen, Strände, Grenzgebirge am Weltrand (kein Insel-Endlos-Ozean),
  klimabasierte Schneegrenze (Höhe + Breitengrad + Noise),
  Biome über Temperatur-/Feuchtigkeits-Noise (Wiese, Laubwald, Kiefernwald, Schneelandschaft, Gebirge)
- **Feste Bäume**: Eiche, Kiefer/Tanne, Birke, Apfelbaum – abstandskontrolliert mit Hang- und Untergrundprüfung,
  einzelne Kiefern auch in hohen Berglagen
- **Vegetation**: Grasbüschel, rote und weiße Blumen und Büsche (auch Beerensträucher) –
  biomabhängig auf Wiesen und Waldlichtungen, ohne Kollision, mit Alpha-Scissoring
- **Textursystem**: vollprozeduraler 8x8-Atlas, Sub-Blöcke greifen auf das passende 4x4-Viertel der
  8x8-Seitentextur zu; Laub mit Alpha-Scissoring (kein Sortieren nötig)
- **Licht & Schatten**: richtungsabhängiges Sonnenlicht pro Blockseite (Tagesverlauf),
  Sonnenlicht-Spalten + Flood-Fill, Fackeln/Laternen/Glut als Lichtquellen mit Flacker-Glühen,
  markante Ambient Occlusion an Kanten und Ecken, kühles Mondlicht und Nachtambiente
- **Atmosphäre & UI**: Komfort-Vignette gegen Bewegungsübelkeit, Kälte-Frost-Vignette,
  Unterwasser-Overlay mit Kurzsicht-Nebel, ziehende Wolken im Himmel, Fadenkreuz,
  Hotbar mit Blocknamen, Kälteanzeige, Uhrzeit und Wetteranzeige
- **Wasser**: echte Seen und Flüsse, animierte Wellen, Sonnenspiegelung und Fresnel-Schimmer,
  blaues Unterwasser-Fogging beim Eintauchen
- **Wetter-Partikel**: fallender Schnee (taumelnd) und Regen (schnell, windversetzt) um den Spieler
- **Spieler**: Physik, Kollision, Schwimmen, Flugmodus (Debug), Kälte-Vignette mit wärmenden Feuerstellen
- **Fuchs-Begleiter** mit Zustandsautomaten (Folgen, Sitzen, Schlafen, Spielen, Schutz suchen, Hunger)
- **Waldwächter** mit Agitationswert: rücksichtsloser Kahlschlag macht sie unruhig und sie drängen zurück
- **Tiere**: Hasen (hüpfend), Schafe, Hirsche und kreisende Vögel – biombasiertes Spawnen,
  Fluchtinstinkt vor dem Spieler, animierte Beine, Ohren und Flügel
- **Wetter** (Klar → Bedeckt → Regen/Schneefall – Schneefall in kalten Biomen) mit weichem Übergang,
  Nebel und Kälte-Einfluss; saubere Schneegrenze an Bergen ohne gefleckte Übergänge
- **Dynamische Musik** (prozedurale Piano-artige Synthese) mit Tag/Nacht- und Wetter-Crossfade + Regenrauschen
- **HUD**: Hotbar mit Block-Vorschau und Stückzahl, Modus-/Zeitanzeige, Hinweistexte, prozeduraler 3x5-Font

## Bauen

```bash
sudo apt install build-essential libglfw3-dev   # Ubuntu/Debian
make            # baut ./ll (Spiel) und build/ll_test (Headless-Tests)
make test       # führt die Headless-Tests aus (keine GPU nötig)
./ll            # Spiel starten
```

Ohne installiertes GLFW baut `make` nur die Headless-Testsuite (Spiellogik ohne Fenster).

### Steuerung

| Taste | Funktion |
|---|---|
| `WASD` | Bewegen |
| `Maus` | Umsehen |
| `Linksklick` | Abbauen (im aktuellen Modus) |
| `Rechtsklick` | Platzieren (im aktuellen Modus) |
| `Mausrad` | Modus wechseln: 2x2x2 (Grob) / 1x1x1 (Detail) |
| `1–9` | Hotbar-Slot wählen |
| `F` | Fuchs füttern (Beeren/Äpfel) |
| `G` | Flugmodus (Debug) |
| `Shift` / `Strg` | Schleichen / Sprinten |
| `Leertaste` | Springen |
| `ESC` | Beenden |

## Architektur

```
src/
  core/     util.h/.c (Mathe, vec3, mat4), noise.h/.c (Hash, fBm, Ridge)
  world/    blocks (Katalog), chunk (VoxelBlock2x2x2, WorldChunk, Licht), world (Chunk-Manager, Raycast)
  gen/      terrain (Höhenkarten, Biome, Flüsse, Schichten), trees (Blueprints, Platzierung)
  render/   atlas (prozedurale 8x8-Texturen + Font), mesh (Face-Culling, 8x8/4x4-UVs),
            gl_loader (eigener GL-3.3-Loader), renderer (Shader, Sky, Wasser, Vignette, HUD)
  game/     player (Physik, Dual-Mode-Bauen), followers (Fuchs, Waldwächter),
            creatures (Hasen, Schafe, Hirsche, Vögel), weather (Wetter, Kälte), inventory,
            game (Spielzustand, Streaming)
  audio/    audio (prozedurale Musik-Synthese, Wetter-Crossfade, WAV-Export)
  platform/ platform_glfw (Fenster/Eingabe)
tests/      headless_test.c (GPU-freie Testsuite)
third_party/ glfw3_ci_shim.h (nur für CI-Kompiliercheck ohne libglfw3-Header)
```

Der eigentliche Build verwendet den System-Header `<GLFW/glfw3.h>`; der Shim wird nur gezogen, wenn
`pkg-config` kein `glfw3` findet (z. B. im CI-Syntax-Check).

## Roadmap

Siehe [docs/ROADMAP.md](docs/ROADMAP.md) – Möbel/Dachformen, Rucksack-Inventar & Erkundungskarte,
Crafting, Speicherrstände, Sound-Backend (ALSA/SDL), Partikel u. v. m.

## Lizenz

MIT – siehe [LICENSE](LICENSE).
