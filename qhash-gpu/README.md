# QHash GPU Test

Test program for the original CUDA/custatevec QHash implementation.

## Requirements

- CUDA Toolkit (tested with 11.x/12.x)
- cuQuantum SDK (custatevec)
- NVIDIA GPU with compute capability 7.0+ (adjust `sm_70` in Makefile if different)

## Building

1. Adjust paths in `Makefile.gpu` if needed:
   ```makefile
   CUDA_PATH ?= /usr/local/cuda
   CUQUANTUM_PATH ?= /usr/local/cuquantum
   ```

2. Build:
   ```bash
   make -f Makefile.gpu
   ```

3. Run:
   ```bash
   ./test_qhash_gpu
   ```

## Expected Output

The CPU implementation produces these hashes:

```
QHash of 'Hello, QHash!' (nTime=1700000000):
265b7fed0d77ff56f7ed8de20044fe847030ea391a25ee8bd0b547630d4e4629

After Reset and rehash:
265b7fed0d77ff56f7ed8de20044fe847030ea391a25ee8bd0b547630d4e4629

QHash of 'Hello, QHash!' (nTime=1760000000, above threshold):
0e93eca13dce1265005cd5b27340c3635219b6eda4f329f42466e5ae0b08e652
```

The GPU version should produce identical output if the implementations match.

## Troubleshooting

If you get linking errors for custatevec:
```bash
export LD_LIBRARY_PATH=$LD_LIBRARY_PATH:/usr/local/cuquantum/lib64
```

If CUDA architecture mismatch, change `-arch=sm_70` to match your GPU:
- RTX 3070: sm_86
- RTX 4090: sm_89
- RTX 5080: sm_100 (Blackwell)
