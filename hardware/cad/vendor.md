# Third-party component models

The assembly (`step/rc-car_assembly.step`, `fusion/rc-car_overview.f3d`) contains reference
models of purchased components. They were **not designed in this project**. Sources are listed
below so anyone can download them from the original author.

> **Licence check before publishing.** Licences were not verified file by file.
> Models from GrabCAD are normally covered by the GrabCAD Terms of Use, which do not allow
> redistribution. The ESP32 board and the rocker switch come from GrabCAD and are embedded in
> the full assembly files. Before making the repository public, either confirm the author's
> permission or replace/remove those two models from the assembly export.
> The printed parts (`step/parts/`, `print/`) contain only original geometry.

| Component | Used in assembly as | Source |
|---|---|---|
| ESP32 NodeMCU-32S, 38 pin | ESP32 NodeMCU-32S | [GrabCAD – ESP32 WROOM-32S NodeMCU-32S](https://grabcad.com/library/esp32-wroom-32s-nodemcu-32s-1) |
| L298N motor driver | L298N Module | [FreeCAD-library – L298N](https://github.com/FreeCAD/FreeCAD-library/tree/master/Electrical%20Parts/Motor%20Drivers/L298N) |
| Electrolytic capacitor 1000 µF, D10 × 16 | Cap 1000uF 16V | [KiCad Packages3D – C_Radial_D10.0mm_H16.0mm_P5.00mm](https://gitlab.com/kicad/libraries/kicad-packages3D) |
| Pin header 1 × 3, 2.54 mm | Pin Header 1x03 | [KiCad Packages3D – PinHeader_1x03_P2.54mm_Vertical](https://gitlab.com/kicad/libraries/kicad-packages3D) |
| Schottky diode 1N5819, DO-41 | Diode 1N5819 | [KiCad Packages3D – D_DO-41_SOD81_P10.16mm_Horizontal](https://gitlab.com/kicad/libraries/kicad-packages3D) |
| Ceramic capacitor 100 nF | Cap 100nF ceramic | [KiCad Packages3D – C_Disc_D5.0mm_W2.5mm_P5.00mm](https://gitlab.com/kicad/libraries/kicad-packages3D) |
| Resistor 1/4 W axial | Resistor 1-4W | [KiCad Packages3D – R_Axial_DIN0207_L6.3mm_D2.5mm_P7.62mm_Horizontal](https://gitlab.com/kicad/libraries/kicad-packages3D) |
| Servo SG90 | Servo SG90 | [FreeCAD-library – SG-90](https://github.com/FreeCAD/FreeCAD-library/tree/master/Electrical%20Parts/Servos/SG-90) |
| SG90 horn, 1 arm | SG90 Horn 1-arm | [FreeCAD-library – SG-90](https://github.com/FreeCAD/FreeCAD-library/tree/master/Electrical%20Parts/Servos/SG-90) |
| TT gear motor 1:48 | TT Motor 1-48 | [Adafruit_CAD_Parts – 3777 TT Motor](https://github.com/adafruit/Adafruit_CAD_Parts/tree/main/3777%20TT%20Motor) |
| Wheel Ø65 mm (TT kit) | Wheel 65mm | [FreeCAD-library – Yellow_wheel_65mm](https://github.com/FreeCAD/FreeCAD-library/tree/master/Electrical%20Parts/Motors/DC%20motor/Yellow_wheel_65mm) |
| Bearing 623ZZ | Bearing 623ZZ | [FreeCAD-library – 623ZZ Ball Bearing](https://github.com/FreeCAD/FreeCAD-library/tree/master/Mechanical%20Parts/Bearings) |
| Bearing MR63ZZ | Bearing MR63ZZ | Modelled in this project from [NSK MR63ZZ](https://www.nsk.com/engineering/mr63zz-esm-md.html) dimensions |
| Mini 560 5 V buck converter | Mini560 5V Buck | [TrailCurrentKiCADLibraries – Mini560](https://github.com/trailcurrentoss/TrailCurrentKiCADLibraries) |
| Battery holder 2 × 18650 | Battery Holder 2x18650 (with cells) | [makerspet/store – BAT-HLD-2X18650](https://github.com/makerspet/store/tree/main/BAT-HLD-2X18650) |
| 18650 cell | Bateria 18650 | [mini-bluetooth-speaker – 18650 cell reference](https://github.com/rishigovindnair-web/mini-bluetooth-speaker) |
| Rocker switch KCD1-101, 21 × 15 mm | Rocker Switch KCD1 21x15 | [GrabCAD – Rocker switch KCD1-101](https://grabcad.com/library/rocker-switch-kcd1-101-2pin-3pin-1) |
| Fuse holder 5 × 20 mm | Fuse Holder 5x20 | [KiCad Packages3D – Fuseholder_Cylinder-5x20mm_Stelvio-Kontek_PTF78](https://gitlab.com/kicad/libraries/kicad-packages3D) |
| Heat-set insert M3 short | Heat-set Insert M3 short | [Printables #482734 – CNC Kitchen inserts](https://www.printables.com/model/482734-threaded-inserts-heat-set-inserts-by-cnc-kitchen) |
| Nut M3 (ISO 4032 / DIN 934) | Nut M3 DIN934 | [FreeCAD-library – ISO4032 Hex Nut M3](https://github.com/FreeCAD/FreeCAD-library/tree/master/Mechanical%20Parts/Fasteners/Nuts/Metric) |
| Nyloc nut M3 (DIN 985) | Locknut M3 DIN985 | [FreeCAD-library – Nyloc nut M3](https://github.com/FreeCAD/FreeCAD-library/tree/master/Mechanical%20Parts/Fasteners/Nuts/Metric) |
| Washer M3 (DIN 125) | Washer M3 DIN125 | [FreeCAD-library – DIN 125 M3 washer](https://github.com/FreeCAD/FreeCAD-library/tree/master/Mechanical%20Parts/Fasteners/Washers/Metric) |
| Screws (simplified) | Fasteners (simplified) | Simplified geometry modelled in this project |
