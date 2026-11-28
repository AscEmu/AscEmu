# AscEmu – Projekt- & Entwicklungsrichtlinien

## Architektur & Runtime-Expansion-Dispatching
- **Stack:** C++20/C++23 WoW-Emulator (`LogonServer`, `WorldServer`), Unified Multi-Expansion Build (Classic bis Midnight 12.x sowie Modern Classic). Aktueller Test-Fokus wenn ich keine Expansion vorgebe: **Cataclysm 4.3.4 (Build 15595)**.
- **Keine neuen `#if VERSION_STRING`-Makros:** Bestehende Präprozessor-Abfragen schrittweise durch Runtime-Dispatching ersetzen.
  - **Header-ABI:** Niemals `#if VERSION_STRING` um Klassen-/Struct-Member setzen; alle Member immer deklarieren und Enum-Puffer auf Maximalgröße auslegen.
  - **Server-Ressourcen & DB-Logik:** Über `WoW::isServerExpansion(...)` und `WoW::isServerExpansionAtLeast(...)` prüfen.
  - **Network I/O & Paket-Layouts:** Über `ClientProtocol` (`m_protocol`) prüfen – z. B. `isClassic()`, `isTbc()`, `isWotlk()`, `isCata()`, `isMop()`, `isWoD()`, `isLegion()`, `isBfA()`, `isShadowlands()`, `isDragonflight()`, `isTheWarWithin()`, `isMidnight()`, `isForever()`, `isTheWarWithinOrLater()`, `isMainlineAtLeast(...)`, `isMainlineAtMost(...)`.
  - **Gameplay-Features in Sessions:** Server- und Client-Stand gemeinsam prüfen (`WoW::isServerExpansionAtLeast(...) && m_protocol.isContentAtLeast(...)`).
  - **Verboten:** Rohe Vergleichsoperatoren (`>=`, `<=`, `<`, `>`) direkt auf `m_protocol.expansion` (Fallen: `Unknown = 255` und Modern Classic `>= 50`).

## DBC / DB2 Pipeline (`WDB`)
- Unified C++20-Pipeline nutzen: `WDBStructuresRaw.hpp` (ohne `'d'`, `'x'`, `'X'`-Felder, exakte Byte-Größe prüfen), `WDBStructures.hpp`, `DbcTraits` (`DbcVersionLayouts`) und `WDB::loadUnifiedWDBStore` mit Generic-Lambda.

## C++-Standards
- `std::unique_ptr` / `std::shared_ptr` statt rohem `new`/`delete`.
- Naming: `PascalCase` (Typen), `lowerCamelCase` (Methoden/Variablen), `UPPER_SNAKE_CASE` (Konstanten). Code-Kommentare auf Englisch.

## Token-Sparsamkeit
- Große Dateien (`Object.cpp`, `Player.cpp`, `WorldSession.cpp`, `Spell.cpp`) niemals komplett lesen, sondern gezielt per Suche oder engem Zeilenbereich (`start_line`/`end_line`) laden.
- `src/scripts/` nicht rekursiv durchsuchen, außer eine Datei, NPC-ID oder Quest-ID wird explizit genannt.

## Antwortstil
- Kurz, direkt und technisch präzise ohne unnötige Ausschmückungen.