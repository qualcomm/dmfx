# text2binarymap

`text2binarymap` converts linker map text into DMFX's shared Bitsery binary
map format (`.map.bin`).

Supported source formats:

- ELD text map (`--text-map`)
- GNU ld.bfd text map (`--gnu-map`)

## Why Use It

Use this tool when your build already produces text maps but does not run
`DMFXPlugin` directly. The converted `.map.bin` can then be opened by:

- `dmfx`
- `dmfx-query`
- `DMFXPy`

## Synopsis

```console
text2binarymap [--text-map <path> | --gnu-map <path>] [-o <path>]
```

## Behavior

- exactly one input format flag is required (`--text-map` or `--gnu-map`);
- output path is printed to stdout;
- default output naming:
  - source ends with `.map` -> `<source>.bin`
  - otherwise -> `<source>.map.bin`;
- fields unavailable in source text remain schema defaults;
- conversion diagnostics are printed to stderr as `Info:` messages.

## Examples

Default output path from ELD map:

```console
text2binarymap --text-map build/app.map
# Prints build/app.map.bin and creates that file.
```

Explicit output path:

```console
text2binarymap --text-map build/app.map -o out/custom.map.bin
# Prints out/custom.map.bin and creates that file.
```

GNU map conversion:

```console
text2binarymap --gnu-map build/app.gnu.map
# Prints build/app.gnu.map.bin and creates that file.
```

## Recommended Follow-Up Validation

```console
dmfx-query --map-file build/app.map.bin --summary-only
```

This quickly confirms the converted file is readable and structurally complete.
