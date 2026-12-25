# Tooie map layout file (asset 0x955 + map id)

Big endian. Worked out from Tooie's loader (`gsworldDll_entrypoint_0`, `800BDC68`, `800BDC90`, `800C90F4`, `cadbio`) and checked with a parser that walks all 235 retail layouts to their last byte. `src/kazooie_layout.cpp` writes such files.

There is no header. The file is a run of sections, each starting with one tag byte, until tag `00`.

| Tag | Section |
|---|---|
| `00` | end of file |
| `01` | cube grid with its own objects |
| `02`, `05` | no contents (`05` ends almost every retail file, just before `00`) |
| `03` | followed by one `00` byte (seen only after section `01`) |
| `04` | lighting |
| `06` | cameras |
| `07` | object list for the whole map |

226 of the 235 maps use exactly `06 07 04 05 00`. Use that order.

## 06 cameras
`06`, then either `00` (no cameras) or `14 u32 highest_camera_id`, the cameras, then `00`.
Each camera: `01 u32 id`, `02 u32 type`, fields, `00`. Every field is a tag and 4 bytes, except 3, 4 and 5 (12 bytes), 6 and 7 (8 bytes) and 0A (2 bytes).

## 07 objects
`07`, then `0A u32 count` + count x 20-byte records, optionally `08 u32 count` + count x 12-byte props, then `01`.

## 04 lighting
`04`, then blocks, then `00`:
- `07 u8 count` (number of lights), then per light an optional `08`, then `01 02 f32[3] position 03 f32[2] radii 04 u32[3] colour`
- `05 04 u32[3]`, `06 04 u32[3]` colours
- `09 02 f32[3] direction 04 u32[3] colour`

## 01 cube grid (few maps, not needed for ours)
`01 s32 min[3] s32 max[3]`, then for every cube: `03`, `0A u8 n` (`0B` + n x 20 bytes when n > 0), `08 u8 n` (`09` + n x 12 bytes when n > 0), ended by `01`. After the last cube, `00`. An empty cube is just `01`.

## The 20-byte object record
| Offset | Type | Meaning |
|---|---|---|
| 0 | s16[3] | position |
| 6 | u16 | bits 15-7 radius, bits 6-1 category, bit 0 zero |
| 8 | u16 | id |
| 10 | u8, u8 | second byte is the entry condition on warps, else 0 |
| 12 | u32 | bits 31-23 yaw in degrees, bits 22-0 value (scale, 100 = normal) |
| 16 | u32 | link fields; the low byte pair is usually 0x0100 |

Categories: 6 object, 5 warp, 9 camera region, 7 and 8 other regions, 3 scripted trigger.

## Entrances
Entrance N is a category 6 record whose id is N (0 to 0x29). Banjo appears there facing its yaw. Typical bytes 6-7: `19 0C` (radius 50, category 6). Id 0x29 + N is the matching spot beside the door (N = 1 gives 0x2A).

## Warps
A category 5 record is a sphere that takes Banjo to another map:
- id = destination map - 0xA0, as a u16
- the low 23 bits at offset 12 = entrance number in the destination
- byte 11 = condition; 0 is the plain case on most doors

Checked on every retail warp: 470 of the 495 distinct warps land on a matching entrance record. The other 25 are 21 to the train (0xFB, renumbered in code), 3 to maps 0xB0 and 0xB1, which have no layout I could read, and 1 to 0xB9.

**Kazooie maps are below 0xA0, so the id wraps:** map 0x69 is `0x69 - 0xA0` = `FFC9`. The code adds 0xA0 to an unsigned value, so it holds 0x10069 until it is stored as 16 bits, which gives 0x69. Banjo-Kazooie together skips the level lookup in between. The other characters do not, so mask the map to 16 bits at the start of `gcsectionskip_entrypoint_1` (argument a1) to be safe.

## Kazooie entrance numbers
Kazooie looks an entrance up by object id (`nodeprop_getExitActorId`, `src/core2/gccube.c`):
1:001 2:002 3:015 4:076 5:077 6:078 7:079 8:07A 9:07B A:07C B:07D C:07E D:07F E:075 F:074 10:073 11:072 12:103 13:104 14:105 15:106 16:107 17:158 18:15A 19:15C, 5B:1CD 5C:1CE 5D:1CF 5E:1D0 5F:1D1 60:1D2 61:1D3 62:1D4, 65:379.
Write 1 to 0x19 unchanged. Renumber 5B-62 to 1A-21 and 65 to 22, because Tooie treats 0x2A and up as door spots. Entrances 0x80 and up are positions held in code, not in the layout.

Kazooie's warps are category 3 records whose id indexes `sWarpFunctions` (`src/core2/code_AD110.c`); each function in `code_956B0.c` names its map and entrance.

## The link field (offset 16)
- bits 31-21: this record's own number. It only has to be different from the others in the same map (10 retail maps do repeat one).
- bits 20-10: the number of the next record in a path, or 0. Objects that follow a path point at category 8 records, so keep these two fields together when copying a path.
- bits 9-0: flags, 0x100 on nearly every record. Bit 5 multiplies the radius by 5 on regions.

For records you make yourself, use `(number << 21) | 0x100`, with number from 1.
