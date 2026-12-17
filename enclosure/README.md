# Enclosure and mechanical assembly

The scale has a 3D-printed ABS enclosure with a separate weighing platform and four adjustable
M6 feet. A St3sp steel plate stiffens the base under load. The Keli AM1 load cell supports the
platform, and the lid carries the LCD1602.

## Parts and files

| Part | Material or function | CAD | Print file |
|---|---|---|---|
| Base | ABS, supports the PCB and the mechanical assembly | [STEP](models/base.step) | [STL](print/base.stl) |
| Lid | ABS, carries the display | [STEP](models/lid.step) | [STL](print/lid.stl) |
| Weighing platform | ABS, attaches to the load cell | [STEP](models/platform.step) | [STL](print/platform.stl) |
| Stiffening plate | St3sp steel, mounts to the base | [STEP](models/stiffening-plate.step) | |

The STEP part models come from the reinforced KOMPAS-3D assembly. The STL files use millimetres.
The original base STL has open and non-manifold edges. A [closed mesh exported from the base STEP](print/base-from-step.stl)
is also available for slicing. The thesis specifies ABS-2020 for the enclosure. It gives no
slicer profile, layer height, or infill settings.

The [assembly drawing with overall dimensions](drawings/device-assembly-drawing-dimensions.pdf)
shows the maximum length, width, and height. The
[original drawing](drawings/device-assembly-drawing.pdf) and
[parts specification](drawings/device-specification.pdf) are in Russian.

The drawing calls out item 13 at a countersunk platform screw. Use the M6 × 40 countersunk
screws listed as item 10 in the specification. Item 13 is an M3 nut.

## Assembly

1. Fit the threaded inserts and fasten the steel plate to the base. Use the assembly drawing
   to locate the inserts and identify the fasteners.
2. Mount the load cell and the electronics module. Fit the two pushbuttons, the warning LED,
   and the panel power connector. Mount the LCD1602 in the lid.
3. Wire the display, buttons, LED and power connector as shown in the assembly drawing.
   The device specification lists a panel USB-C connector wired to the PCB's USB mini-B
   connector. See the [schematic](../hardware/images/schematic.svg) for the load cell wiring.
4. Secure the lid, attach the weighing platform to the load cell through the lid opening,
   then fit the four adjustable feet. Use the feet to level the scale before weighing.

See the [hardware documentation](../hardware/README.md) for the PCB, schematic, and connector assignments.
