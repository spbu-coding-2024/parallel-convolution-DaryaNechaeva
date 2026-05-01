# Image Convolution — Task 1: Sequential

Simple CLI tool for applying convolution filters images.

## Build & Run

```bash
make                    # build
./conv in.bmp out.bmp --filter sharpen   # apply filter
make test               # run tests
```

## Usage

```bash
./conv <input> <output> --filter <name> [--repeat=N]
```

**Filters**: identity, blur, gaussian, sharpen, edges, emboss

**Formats**: BMP, PNG, JPEG

## Example

```bash
./conv photo.jpg result.png --filter edges
```

## Performance (sequential, white_cat.jpeg, avg over ×100 runs)

| Filter   | Kernel | Time (ms) |
| -------- | ------ | --------- |
| sharpen  | 3×3    | 30.7      |
| sharpen5 | 5×5    | 75.9      |
| sharpen7 | 7×7    | 144.6     |
| sharpen9 | 9×9    | 235.6     |

Runtime scales roughly as kernel area (k²): 3×3→9×9 gives ~7.7× slowdown vs theoretical 9×.
Single runs show up to 30% variance; repeated runs stabilize within ~2%
