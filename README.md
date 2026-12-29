# LSB Image Steganography in C

A modular C implementation for hiding and extracting text payloads inside BMP images using file-level encoding and decoding routines, bundled with sample cover/stego assets and verification files.

## Project Structure

- `main.c` — Entry point and command-line orchestration
- `encode.c` / `encode.h` — Encoding logic, validation, and embedding interface
- `decode.c` / `decode.h` — Extraction and payload reconstruction interface
- `common.h` — Shared types, constants, and status definitions
- `beautiful.bmp` — Sample cover BMP image
- `stego.bmp` — Sample stego BMP image generated from the cover image
- `secret.txt` — Sample input secret payload
- `out_secret.txt` — Decoded output payload for verification

## Building

Compile the source files with `gcc` from the `Stegnography_skeleton` directory:

```bash
gcc -Wall -Wextra -std=c11 -o stego main.c encode.c decode.c


# Example workflow (adjust flags if your main.c uses positional arguments)
./stego -e beautiful.bmp secret.txt stego.bmp
./stego -d stego.bmp out_secret.txt
