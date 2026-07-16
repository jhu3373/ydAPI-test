# ydapi Samples

This project contains sample C++ programs for the `yd` trading API.

## Remaining sample files

- `cpp/test_502.cpp` - 502-specific API sample
- `cpp/test_change_password.cpp` - change password sample
- `cpp/test_info_cash.cpp` - cash account info sample
- `cpp/test_info.cpp` - general account/info sample
- `cpp/test_latency.cpp` - latency/order timing sample
- `cpp/test_quick_cancel.cpp` - quick cancel sample
- `cpp/test_raw_protocol.cpp` - raw protocol packet sample
- `cpp/test_select.cpp` - connection select sample

## Build

Run from project root:

```bash
make
```

Compiled binaries are placed in `bin/`.

## Notes

- `bin/` is for generated executables.
- `logs/` stores historical log files.
- `config/` stores API configuration files.
- `include/` stores versioned API headers.
- `lib/` stores versioned library binaries.
