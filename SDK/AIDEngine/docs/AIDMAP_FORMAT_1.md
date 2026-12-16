# AIDMAP v1 – export/import contract

Az editor exportcsomagja ZIP alapú `.aidmap` fájl. Kötelező fájlok: `manifest.json`, `maps/<id>.json`; opcionális: `textures/`, `models/`, `materials/`, `prefabs/`, `navigation/`, `audio/`. A manifest rögzíti a `formatVersion`, `minimumEngineVersion`, `mapId` és asset-lista mezőket.

Példa manifest:
```json
{
  "format": "AIDMAP",
  "formatVersion": 1,
  "minimumEngineVersion": "1.0.2",
  "mapId": "level_01",
  "entry": "maps/level_01.json",
  "assets": {"textures": [], "models": [], "materials": [], "prefabs": []}
}
```

A loadernek a manifest verzióját és minden relatív asset útvonalat ellenőriznie kell; abszolút útvonal és `..` szegmens elutasítandó.
