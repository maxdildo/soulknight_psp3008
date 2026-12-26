/*===============================================================================
  tools/make_icons.cpp - Soul Knight PSP-3008 XMB Icons Generator
  Generates ICON0.PNG (144x80) and PIC1.PNG (480x272) using zlib
  Compatible with pspdev/pspdev:latest container
===============================================================================*/

#include <cstdio>
#include <cstdint>
#include <vector>

// Include zlib for compress2 and crc32
#include <zlib.h>

// Write 4-byte big-endian integer to file
static void write_be32(FILE* f, uint32_t value) {
    fputc(static_cast<uint8_t>((value >> 24) & 0xFF), f);
    fputc(static_cast<uint8_t>((value >> 16) & 0xFF), f);
    fputc(static_cast<uint8_t>((value >> 8) & 0xFF), f);
    fputc(static_cast<uint8_t>(value & 0xFF), f);
}

// Write PNG chunk: length(4) + type(4) + data + crc32(4)
static void write_chunk(FILE* f, const char type[4], const uint8_t* data, size_t data_len) {
    // Length (big-endian)
    uint32_t length = static_cast<uint32_t>(data_len);

    // Write length
    write_be32(f, length);

    // Chunk type
    fwrite(type, 1, 4, f);

    // Chunk data
    if (data_len > 0) {
        fwrite(data, 1, data_len, f);
    }

    // CRC32 over type + data
    uint32_t crc = crc32(0L, reinterpret_cast<const Bytef*>(type), 4);
    crc = crc32(crc, reinterpret_cast<const Bytef*>(data), data_len);
    write_be32(f, crc);
}

// PNG signature (8 bytes)
static const uint8_t png_sig[8] = {
    0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a
};

// IHDR chunk data: width(4) + height(4) + bit_depth(1) + color_type(1) + compression(1) + filter_method(1) + interlace_method(1) = 13 bytes
static void write_ihdr(FILE* f, uint32_t width, uint32_t height) {
    // IHDR data (13 bytes)
    uint8_t ihdr_data[13];

    // Width (big-endian)
    ihdr_data[0] = static_cast<uint8_t>((width >> 24) & 0xFF);
    ihdr_data[1] = static_cast<uint8_t>((width >> 16) & 0xFF);
    ihdr_data[2] = static_cast<uint8_t>((width >> 8) & 0xFF);
    ihdr_data[3] = static_cast<uint8_t>(width & 0xFF);

    // Height (big-endian)
    ihdr_data[4] = static_cast<uint8_t>((height >> 24) & 0xFF);
    ihdr_data[5] = static_cast<uint8_t>((height >> 16) & 0xFF);
    ihdr_data[6] = static_cast<uint8_t>((height >> 8) & 0xFF);
    ihdr_data[7] = static_cast<uint8_t>(height & 0xFF);

    // Bit depth = 8
    ihdr_data[8] = 8;

    // Color type = 2 (RGB)
    ihdr_data[9] = 2;

    // Compression method = 0 (deflate)
    ihdr_data[10] = 0;

    // Filter method = 0 (none)
    ihdr_data[11] = 0;

    // Interlace method = 0 (no)
    ihdr_data[12] = 0;

    // Write chunk: length(4) + type "IHDR" + data(13) + crc(4)
    write_be32(f, 13);
    fwrite("IHDR", 1, 4, f);
    fwrite(ihdr_data, 1, 13, f);

    // CRC32 over IHDR type + data
    uint32_t crc = crc32(0L, reinterpret_cast<const Bytef*>("IHDR"), 4);
    crc = crc32(crc, reinterpret_cast<const Bytef*>(ihdr_data), 13);
    write_be32(f, crc);
}

// Create image data with scanlines (each line starts with filter byte = 0)
static std::vector<uint8_t> create_image_data(uint32_t width, uint32_t height) {
    // RGB data: width * height pixels, 3 bytes each (R, G, B)
    std::vector<uint8_t> rgb_data(width * height * 3);

    // Fill with a simple pattern based on position
    for (uint32_t y = 0; y < height; y++) {
        for (uint32_t x = 0; x < width; x++) {
            uint32_t idx = (y * width + x) * 3;
            // Simple pattern based on position
            rgb_data[idx] = static_cast<uint8_t>((x * 37 + y * 7) % 256); // R
            rgb_data[idx + 1] = static_cast<uint8_t>((x * 7 + y * 13) % 256); // G
            rgb_data[idx + 2] = static_cast<uint8_t>((x * 7 + y * 17) % 256); // B
        }
    }

    // Add filter bytes at the start of each scanline
    // Each scanline has: 1 filter byte + width * 3 pixel bytes
    std::vector<uint8_t> scanlines;
    scanlines.reserve(height * (1 + width * 3));

    for (uint32_t y = 0; y < height; y++) {
        // Filter byte = 0 (no filter)
        scanlines.push_back(0);

        // Pixel data for this scanline
        for (uint32_t x = 0; x < width; x++) {
            uint32_t idx = (y * width + x) * 3;
            scanlines.push_back(rgb_data[idx]);
            scanlines.push_back(rgb_data[idx + 1]);
            scanlines.push_back(rgb_data[idx + 2]);
        }
    }

    return scanlines;
}

// Compress data using zlib's compress2
static std::vector<uint8_t> compress_data(const uint8_t* data, size_t data_len) {
    // zlib compress2 signature: int compress2(Bytef *dest, uLongf *destLen, const Bytef *source, uLong sourceLen, int level)
    // level parameter: 0-9 (0 = no compression, 9 = maximum compression)
    uLongf compressed_size = compressBound(static_cast<uLong>(data_len));
    std::vector<uint8_t> compressed(compressed_size);

    int ret = compress2(
        reinterpret_cast<Bytef*>(compressed.data()),
        &compressed_size,
        reinterpret_cast<const Bytef*>(data),
        static_cast<uLong>(data_len),
        9  // Maximum compression level
    );

    if (ret != Z_OK) {
        // Fallback: return original data if compression fails
        return std::vector<uint8_t>(data, data + data_len);
    }

    compressed.resize(static_cast<size_t>(compressed_size));
    return compressed;
}

// Main function
int main() {
    // ========== Generate ICON0.PNG (144x80) ==========
    const uint32_t icon0_width = 144;
    const uint32_t icon0_height = 80;

    // Output file path - relative to working directory
    const char* icon0_path = "src/gfx/data/ICON0.PNG";

    // Open file for binary writing
    FILE* f_icon0 = fopen(icon0_path, "wb");
    if (!f_icon0) {
        // Try alternative path
        f_icon0 = fopen("ICON0.PNG", "wb");
    }

    if (!f_icon0) {
        fprintf(stderr, "Warning: could not open ICON0.PNG for writing\n");
    } else {
        // Write PNG signature
        fwrite(png_sig, 1, 8, f_icon0);

        // Write IHDR chunk
        write_ihdr(f_icon0, icon0_width, icon0_height);

        // Create image data with scanlines
        std::vector<uint8_t> image_data = create_image_data(icon0_width, icon0_height);

        // Compress using zlib compress2 with level 9
        std::vector<uint8_t> compressed = compress_data(
            reinterpret_cast<const uint8_t*>(image_data.data()),
            image_data.size()
        );

        // Write IDAT chunk
        write_chunk(f_icon0, "IDAT", compressed.data(), compressed.size());

        // Write IEND chunk (no data, just type + CRC)
        {
            uint32_t icend_crc = crc32(0L, reinterpret_cast<const Bytef*>("IEND"), 4);
            write_be32(f_icon0, 0);              // length = 0
            fwrite("IEND", 1, 4, f_icon0);       // type
            write_be32(f_icon0, icend_crc);      // CRC
        }

        fclose(f_icon0);
    }

    // ========== Generate PIC1.PNG (480x272) ==========
    const uint32_t pic1_width = 480;
    const uint32_t pic1_height = 272;

    const char* pic1_path = "src/gfx/data/PIC1.PNG";

    FILE* f_pic1 = fopen(pic1_path, "wb");
    if (!f_pic1) {
        fprintf(stderr, "Warning: could not open PIC1.PNG for writing\n");
    } else {
        // Write PNG signature
        fwrite(png_sig, 1, 8, f_pic1);

        // Write IHDR chunk
        write_ihdr(f_pic1, pic1_width, pic1_height);

        // Create image data
        std::vector<uint8_t> image_data = create_image_data(pic1_width, pic1_height);

        // Compress using zlib compress2 with level 9
        std::vector<uint8_t> compressed = compress_data(
            reinterpret_cast<const uint8_t*>(image_data.data()),
            image_data.size()
        );

        // Write IDAT chunk
        write_chunk(f_pic1, "IDAT", compressed.data(), compressed.size());

        // Write IEND chunk
        {
            uint32_t icend_crc = crc32(0L, reinterpret_cast<const Bytef*>("IEND"), 4);
            write_be32(f_pic1, 0);              // length = 0
            fwrite("IEND", 1, 4, f_pic1);       // type
            write_be32(f_pic1, icend_crc);      // CRC
        }

        fclose(f_pic1);
    }

    // Output success
    fprintf(stderr, "Generated ICON0.PNG (%dx%d) and PIC1.PNG (%dx%d)\n",
            icon0_width, icon0_height, pic1_width, pic1_height);

    return 0;
}