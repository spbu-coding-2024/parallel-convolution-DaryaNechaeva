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
./conv <input> <output> --filter <name>
```

**Filters**: identity, blur, gaussian, sharpen, edges, emboss

**Formats**: BMP, PNG, JPEG

## Example

```bash
./conv photo.jpg result.png --filter edges
```
