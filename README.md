# DecoForge 0.1.0

DecoForge is a Geode mod prototype for decorating selected Geometry Dash editor blocks with procedural patterns.

## Included
- Eight presets: Hell, Modern, Simple, Aquatic, Heaven, Dark, Happy, and Pixel.
- Live editor preview that updates when a style or support setting changes.
- Optional auto-support structures: underside beams, posts, and feet.
- Optional palette Color Triggers for generated main/support colors.
- Generated objects inserted through the editor paste/undo path.
- Safety cap of 1,800 generated pieces and 48 selected source objects per pass.

## Android build
The GitHub Actions workflow builds an Android arm64 Geode mod package (.geode), not an APK. The first CI run is the first compile/integration test; the source is not claimed to be compiled or tested until that run succeeds.

1. Open the repository Actions tab.
2. Select "Build DecoForge for Android" and run the workflow (the initial push also triggers it).
3. Download the artifact from a successful run.
4. Extract the .geode file and copy it to the Geode mods folder:
   /storage/emulated/0/Android/media/com.geode.launcher/game/geode/mods/
5. Restart Geometry Dash/Geode and enable DecoForge.

## Important limitations
- The generator uses square-tile geometry as a procedural base, not a custom sprite/texture library.
- The preview is a temporary editor overlay; only GENERATE inserts permanent objects.
- Palette triggers are placed before the selected section near Y=0; check their placement in playtest, especially for vertically separated sections.
