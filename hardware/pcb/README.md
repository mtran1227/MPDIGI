# MPDIGI PCB Fabrication Files

This directory contains the fabrication outputs exported for the MPDIGI PCB.

## Gerber Layers

| File | Layer / Purpose |
| --- | --- |
| `Gerber_TopLayer.GTL` | Top copper |
| `Gerber_BottomLayer.GBL` | Bottom copper |
| `Gerber_TopSolderMaskLayer.GTS` | Top solder mask |
| `Gerber_BottomSolderMaskLayer.GBS` | Bottom solder mask |
| `Gerber_TopPasteMaskLayer.GTP` | Top solder paste |
| `Gerber_BottomPasteMaskLayer.GBP` | Bottom solder paste |
| `Gerber_TopSilkscreenLayer.GTO` | Top silkscreen |
| `Gerber_BottomSilkscreenLayer.GBO` | Bottom silkscreen |
| `Gerber_BoardOutlineLayer.GKO` | PCB board outline |
| `Gerber_DrillDrawingLayer.GDD` | Drill drawing |
| `Gerber_DocumentLayer.GDL` | Fabrication/documentation layer |

## Drill Files

| File | Purpose |
| --- | --- |
| `Drill_PTH_Through.DRL` | Plated through-hole drill data |
| `Drill_PTH_Through_Via.DRL` | Plated via drill data |
| `Drill_NPTH_Through.DRL` | Non-plated through-hole drill data |

## Manufacturing / Test Files

- `FlyingProbeTesting.json` — flying-probe electrical test data exported with the PCB package.
- `How-to-order-PCB.txt` — ordering information included with the fabrication export.

## Fabrication

These files are the manufacturing outputs for the board. When ordering the PCB, package the fabrication files in this directory into a ZIP and upload that archive to the selected PCB manufacturer.

The electrical design corresponding to this PCB is documented in `../wiring/MPDIGI_SCHEMATIC.pdf`.
