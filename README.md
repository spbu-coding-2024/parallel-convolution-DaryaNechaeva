# Image Convolution

Simple CLI tool for applying convolution filters to images.
Supports sequential and parallel execution via OpenMP.

## Build & Run

```bash
make                  # build
make test             # run tests
make bench            # run benchmarks → results/bench.csv
```

## Usage

```bash
./conv <input> <output> --filter <name> [--strategy <name>] [--repeat=N]
```

**Filters**: identity, blur, gaussian, sharpen, edges, emboss
(add suffix 5/7/9 for larger kernels, e.g. `gaussian9`)

**Strategies**: sequential, rows, cols, pixels, tiles

**Formats**: BMP, PNG, JPEG

## Example

```bash
./conv photo.jpg result.png --filter gaussian7 --strategy rows
```

## Performance

See [BENCHMARK.md](benchmarks/README.md) for full analysis.

```

```
