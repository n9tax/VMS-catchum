# VAX Catchum — VMSINSTAL kit

This directory builds a classic **VMSINSTAL** kit (`CATCHUM010.A`) that installs
the prebuilt Catchum images on any OpenVMS VAX with `@SYS$UPDATE:VMSINSTAL`.

The kit ships **prebuilt images**, so the target machine needs no compiler — you
build them once yourself and then package them.

## 1. Build the images (once, on the VAX)

```
$ SET DEFAULT disk:[...VAXCATCHUM]
$ @BUILD                       ! produces CATCHUM.EXE, CATCONF.EXE
```

## 2. Make the kit saveset

```
$ SET DEFAULT [.KIT]
$ @MAKE_KIT
```

## 3. Install it

```
$ @SYS$UPDATE:VMSINSTAL CATCHUM010 disk:[...VAXCATCHUM.KIT]
```

VMSINSTAL restores the saveset, runs `KITINSTAL.COM`, copies the images into
`SYS$SYSTEM:` and `CATCHUM_SYMBOLS.COM` into `SYS$LIBRARY:`, and prints the
finishing steps.

## 4. Play

```
$ @SYS$LIBRARY:CATCHUM_SYMBOLS  ! (add to SYLOGIN.COM / LOGIN.COM to make permanent)
$ CATCONF                       ! first time only — choose terminal + keys
$ CATCHUM
```

## Kit contents

| File | Role |
|------|------|
| `KITINSTAL.COM` | VMSINSTAL control procedure (install + post-install phases). |
| `MAKE_KIT.COM` | Builds `CATCHUM010.A` from the prebuilt images (run on the VAX). |
| `CATCHUM_SYMBOLS.COM` | Foreign-command definitions, installed to `SYS$LIBRARY:`. |
| `CATCHUM.RELEASE_NOTES` | Release notes. |

## Notes

- The product name `CATCHUM010` encodes version **V1.0** (VMSINSTAL reads the
  trailing three digits as `VV.U`).
- Images install into `SYS$SYSTEM:` (the VMSINSTAL default). Change the
  `PROVIDE_IMAGE` calls in `KITINSTAL.COM` to `PROVIDE_FILE` with a target
  directory to put them elsewhere.
- These procedures follow standard VMSINSTAL conventions but were authored off
  the VAX; if a callback behaves differently on your VMS version, it's a small
  edit in `KITINSTAL.COM`.
