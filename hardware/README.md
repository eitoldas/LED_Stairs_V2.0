# Hardware

The PCB design, with one folder per board revision. A folder is named after the
revision, the same as `HARDWARE_VERSION` in the firmware.

```
hardware/
  v2.0.0/
    source/            EasyEDA project file, holding the schematic and PCB
    exports/
      schematic.pdf
      bom.csv
      gerbers.zip
      pick_and_place.csv
      board.step       3D model, used to design the case
      board.png        picture of the board
```

- Once a board has been ordered, leave its folder as it is. Changes go in a new folder
  with the next revision number.
- Export again after changing the source, so the two always match.
- Which firmware works with which board is listed in the [main README](../README.md#hardware-compatibility).
