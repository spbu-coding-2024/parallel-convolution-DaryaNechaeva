# Image Convolution

Simple CLI tool for applying convolution filters to images.  
Supports single-image processing and a dynamic pipeline for batch processing.

## Build & Run

```bash
make                  # build
make test             # run unit tests
make bench            # benchmarks for parallel convolution → results/bench.csv
make bench_pipeline   # benchmarks for pipeline convolution → results/bench_pipeline.csv
make bench_all        # run all benchmarks & auto-generate plots
```

## Usage

**Single image:**

```bash
./conv <input> <output> --filter <name> [--strategy <name>]
```

**Pipeline mode (batch):**

```bash
./conv --pipeline --filter <name> --workers <N> <in1> <out1> [<in2> <out2> ...]
```

**Filters:** `identity`, `blur`, `gaussian`, `sharpen`, `edges`, `emboss`  
(add suffix `5/7/9` for larger kernels, e.g. `gaussian9`)

**Strategies:** `sequential`, `rows`, `cols`, `pixels`, `tiles`

**Formats:** BMP, PNG, JPEG

## Pipeline Mode

Processes multiple images concurrently using a 3-stage architecture:  
`Reader → [bounded queue] → Convolver → [bounded queue] → Writer`

Key features:

- **Dynamic load balancing:** A dispatcher thread periodically checks queue fill levels and reassigns idle workers between `Reader`, `Convolver`, and `Writer` roles.
- **Backpressure:** Fixed-capacity queues automatically block producers when consumers lag, preventing memory overflow.
- **Worker count:** Minimum 3 threads required (auto-corrected if lower). Default: `4`.
- **Inner parallelism:** Each convolver thread uses OpenMP. In benchmarks, inner threads are fixed to `2` to isolate pipeline scaling effects.

## Example

Single image:

```bash
./conv photo.jpg result.png --filter gaussian7 --strategy rows
```

Batch processing:

```bash
./conv --pipeline --filter edges5 --workers 6 \
    a.png a_out.png b.jpg b_out.jpg c.bmp c_out.bmp
```

## Testing

Tests verify convolution correctness using property-based checks (identity, composition, padding, boundary wrapping, etc.).  
Additionally, an integration test runs the pipeline on multiple images and **compares every output against the standard sequential mode** to guarantee bitwise identical results regardless of worker count or dynamic role switching.

## Performance Analysis

- **Task 1 (Single Image & Strategies):** See [benchmarks/parallel_conv_bench.md](benchmarks/parallel_conv_bench.md) for thread scaling and strategy comparison.
- **Task 3 (Pipeline & Batch Processing):** See [benchmarks/pipeline_conv_bench.md](benchmarks/pipeline_conv_bench.md) for worker scaling, batch size analysis, and dynamic balancing results.
