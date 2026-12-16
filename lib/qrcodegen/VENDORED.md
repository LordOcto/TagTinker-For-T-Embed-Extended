# qrcodegen — vendored copy

- **Origin**: https://github.com/nayuki/QR-Code-generator, directory `c/`, commit
  `9a217d443937f60cc56c1458c39a211d7f2d3af5`, Project Nayuki.
- **License**: MIT (see `LICENSE`), compatible with the project's GPL-3.0.
- **Use**: QR codes for Tags (`src/qr_code.cpp`, Create content > QR code).

## Changes

**None**: `src/qrcodegen.c` and `src/qrcodegen.h` are byte-for-byte copies of the upstream files.
`LICENSE` is the MIT notice taken from the header of those files (upstream has no separate file).

To update: copy `c/qrcodegen.c` and `c/qrcodegen.h` from the new upstream version, update the
commit above, then run `tools/host_tests/run.sh` and `tools/stubs/check_syntax.sh`.
