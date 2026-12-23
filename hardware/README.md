# Hardware

The PCB design, with one folder per board revision. A folder is named after the
revision, the same as `HARDWARE_VERSION` in the firmware.

```
hardware/
  v2.0.0/
    source/
      schematic.json     EasyEDA Standard schematic
    exports/
      schematic.pdf
      bom.csv
      gerbers.zip        what the board is made from
      top_layer.png
      bottom_layer.png
```

- Once a board has been ordered, leave its folder as it is. Changes go in a new folder
  with the next revision number.
- Export again after changing the source, so the two always match.
- Which firmware works with which board is listed in the [main README](../README.md#hardware-compatibility).

## Known issues

- **v2.0.0:** the current sensor output (`C_MON`) goes to GPIO21, which can't read analog
  signals. The firmware reads it on GPIO2, so the board needs a wire from GPIO21 to GPIO2
  for current readings. GPIO21 is unused by the firmware.
