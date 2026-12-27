# CyberLens Pro (VST3 - Windows 64-bit / REAPER)

Plugin dinámico de desenmascaramiento espectral y Master Hub con comunicación entre pistas, botón **DELTA**, etiquetas de instrumentos ampliadas (*Strings/Cuerdas*, *Winds/Vientos*, *Keys/Teclados*, etc.), limpieza automática de instancias inactivas y recomendaciones globales de EQ al finalizar la reproducción.

## Cómo compilar automáticamente en GitHub Actions (sin compilar en tu PC)

1. **Descomprime** el archivo `CYBERLENS_PRO_PROYECTO.zip`.
2. **Crea un nuevo repositorio** en GitHub (por ejemplo `CyberLens-Pro`).
3. **Sube todo el contenido** de la carpeta `CYBERLENS_PRO/` a la raíz de tu repositorio.
   - **IMPORTANTE en Windows:** La carpeta `.github` suele estar oculta. En el Explorador de Windows activa **Ver -> Mostrar -> Elementos ocultos** antes de arrastrar los archivos, o crea manualmente `.github/workflows/build-windows.yml` en GitHub.
4. Ve a la pestaña **Actions** en GitHub. El flujo **Build CyberLens Pro VST3 (Windows x64)** arrancará automáticamente (o haz clic en *Run workflow*).
5. Cuando termine con palomita verde, entra a la ejecución y descarga el Artifact **`CyberLensPro-VST3-Windows-x64`**.
6. Descomprime el Artifact y copia la carpeta **`CyberLens Pro.vst3`** en:
   `C:\Program Files\Common Files\VST3\`
7. Abre **REAPER**, ve a `Options -> Preferences -> Plug-ins -> VST` y presiona **Re-scan**.
