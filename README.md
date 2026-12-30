# calametra-sdk-c

Header-only C / C++ guest SDK for Linux x86-64 (`VMCALL`) and bare-metal System-on-Chip (SoC) firmware (ARM-M, RISC-V, AArch64 MMIO at `0x5FFF_F000`) on the Calametra System Runtime.

## Install

Vendor `calametra_guest.h` directly, or consume via CMake `FetchContent`:

```cmake
FetchContent_Declare(
  calametra_sdk_c
  URL https://calametra.com/downloads/sdk/latest/calametra-sdk-c.tar.gz
)
FetchContent_MakeAvailable(calametra_sdk_c)
target_link_libraries(my_app PRIVATE calametra::guest)
```

Pass `-DCALAMETRA_SDK_LOCAL_STUB=1` for host unit tests outside VMX, or `-DCALAMETRA_SDK_NO_IRQ_MASK=1` for unprivileged ARM/RV32 Thread mode.

## Usage

```c
#include "calametra_guest.h"

calametra_setup_complete(0);
uint64_t sample = calametra_rand_u64();
CALAMETRA_ASSERT_ALWAYS("relay_open_after_cancel", relay_is_open(), sample);
CALAMETRA_ASSERT_SOMETIMES("retry_backoff_triggered", did_backoff, attempt);
CALAMETRA_ASSERT_REACHABLE("relay_close_path", 0);
CALAMETRA_METRIC("bus_latency_us", latency_us);
calametra_finish(0);
```

String-named macros emit metadata into `.calametra.catalog` (`SHF_ALLOC = 0`, zero flash or RAM overhead).

## Documentation

Full guide and ABI reference: https://docs.calametra.com/guides/sdk-walkthrough/

## License

MIT
