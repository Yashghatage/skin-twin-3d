ROBOTIC SKIN / 3D DIGITAL MATERIAL LAB

1. Extract all files together.
2. From this directory run: python -m http.server 8000
3. In desktop Chrome or Edge open: http://localhost:8000
4. Connect ESP32 using the top-right Connect ESP32 button; close Arduino Serial Monitor first.
5. Use Settings to access all existing calibration workflows, mapping wizard, and measurements.
6. Drag to orbit, right-drag or Shift-drag to pan, scroll to zoom. Top / Isometric / Reset buttons change the view.
7. Record captures the 3D viewport to a downloadable WebM video. It does not capture UI overlays.

IMPORTANT: The 3D engine uses Three.js via a public CDN; internet is required on first load.
The 3D sheet is a continuous interpolated visualization of electrode responses, NOT a high-resolution physical measurement map.
Pointer positions are estimates; two touches remain experimental. The unavailable E7 sensor remains unavailable.
The existing ESP32 firmware is unchanged. All saved localStorage mapping/calibration persists on the same browser and localhost:8000 origin.
