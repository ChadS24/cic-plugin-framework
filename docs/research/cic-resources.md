# CIC HIGH icons and graphics

To find a drawing by appearance, generate the local gallery. To look up a number from the repository, open [iconos.csv](iconos.csv). To choose where to use it, see [components and menus](cic-components.md).

## Offline gallery

From the framework root, with Python 3 and your own extraction that keeps the Hmi/data/ro tree, run in PowerShell

```powershell
python -m pip install "Pillow>=9.1"
python tools/cic_resources.py ../01_extracted/HIGH_EFS/mnt/EFS_RO/Hmi/data/ro
Start-Process out/cic-catalog/index.html
```

The argument is the directory that contains `ResDB.bitmap`. To compare versions use `--out out/otra-version`. Keep the XMLs from the same software. If they are missing, references are lost even though images can be decoded. The HTML contains the thumbnails and works without a server. Keep that file local. Only the indexes and the tools are versioned.

Search for `57025`, `play` or the hexadecimal identifier. If you do not know the name, filter by group and browse the pages. From an application rule you can jump to its active and inactive icons. The 225 names in [the editable list](../../tools/cic_icon_names.txt) were assigned by visual inspection. The groups are estimated by ranges. An empty name indicates the drawing is still unclassified. To add it, write a line with the decimal ID, a space and a description, regenerate and review the change in the CSV.

## Player cheat sheet

| Visual use | imageId |
|---|---|
| Previous / play / pause / next | 57015 / 57025 / 57024 / 57022 |
| Rewind / fast forward / stop | 57020 / 57021 / 57026 |
| Another previous / next pair | 56609 / 56610 |
| Note / USB / Bluetooth | 57008 / 57009 / 57006 |
| Artist / list / search | 60508 / 60515 / 60520 |
| Folder / disc | 60500 / 60521 |

In `Plugins/PIM/PIM.xml` lines 204, 208 and 210 use play, previous and next respectively. They repeat at 428/432/434 and 700/704/706. Watch out for 56992 and 56991 from the old 0.8.5 controls, which look like book pages, and 57350, which represents a contact. This inventory preserves the existing behavior.

## From drawing to button

In the `models` block declare the model and in the bar state link it to an already declared action. Fragments to integrate into different sections of the [Sonora lab](emulator-labs.md) XML in its variant with preinstalled resources.

```xml
<imageIdModel id="120" imageId="57015" preinst="TRUE"/>
```

```xml
<toolbarComponents>
  <button id="20" action="113" model="120"/>
</toolbarComponents>
```

Control 20 invokes 113 and queries model 120. Only 57015 identifies the drawing. Check that the local IDs are free before copying. For play, `imageId=57025` corresponds to record 2025 and to handle `0x1000DEC1` (268492481). The rules may store the full handle, computed by adding `0x10000000`. Do not paste the handle in place of the short ID in the model.

## Coverage and traceability

Reference extraction with SHA-256 `fc9a4f611c889f53163f005455020e12ce66564fa0f39348b374feaf4a5552e5`. In nine XMLs, 60 explicit uses of 34 IDs were located, all resolved. The index looks for decimal attributes `imageId`, `iconActiveID`, `iconInactiveID` and `active`/`inactive` of `icon` with double quotes on a single line. Each use keeps path, line, available context, attribute and original value. An empty reference leaves open the possibility of use from code, other packages or dynamic models.

The CSV uses UTF-8 and a semicolon separator. `offset` and `bytes` locate the stored block, before expanding. `primero` (first) links the first exact match according to the SHA-256 of width, height, format and pixels. There are 2,821 IDs and 2,707 distinct combinations. We keep the 114 aliases because the software may reference them separately. It includes backgrounds and frames as well as icons.

## How this version was decoded

1. [The reader](../../tools/cic_resources.py) recognizes `07 03` and `EF BE AD DE` at offset 6. Two big-endian 32-bit integers from byte 18 delimit the index at the end of the file.
2. The index and the compressed blocks begin with a little-endian expanded length. NRV2D is used with bits from the most significant and a local limit of 8 MiB per block. Analysis points of this build at `0x08d53f90` and `0x08d541b4`.
3. After the little-endian counter there are 5,642 records of three little-endian 32-bit integers. The key combines the ID in the high 16 bits and a flag in the low ones. Position and length follow. Flag 2 indicates compression in 2,820 images and 0 direct data in one image and the records.
4. Each high ID has a record at `imageId - 55000` with height, width and format in `>HHB`. The image header `<2s6HBB` contains DM, width, height, origin, end, format and subtype. The match is checked before drawing.
5. For the preview we interpret format 4 as an alpha mask over white (1,130) and 8 and 9 as BGRA (157 and 1,534). The focus color, the background and the final scaling depend on the HMI. The thumbnails fit in 144 × 110. The CSV keeps the original dimensions.

To validate another extraction, compare first the hash, then the counts, the warnings of IDs without an image and the PIM references. Review the correspondences visually before carrying names over to another version.
