#ifndef FORMAT_H
#define FORMAT_H

#include <stdint.h>

/*
 * format.h — Formato de archivo binario del editor
 *
 * El archivo guardado en disco tiene esta estructura:
 *
 *  [FileHeader (20 bytes)] [payload comprimido...]
 *
 * __attribute__((packed)) le dice al compilador que NO agregue
 * bytes de relleno (padding) entre los campos del struct.
 * Sin esto, el compilador podría alinear campos a 4 u 8 bytes
 * y el struct ocuparía más espacio del necesario.
 */

#define MAGIC_NUMBER  0x45443031u   /* "ED01" en hex */
#define ALGO_RLE      0x00u
#define ALGO_HUFFMAN  0x01u

typedef struct __attribute__((packed)) {
    uint32_t magic;           /* Bytes 0-3:  Magic number identificador */
    uint32_t original_size;   /* Bytes 4-7:  Tamaño del texto sin comprimir */
    uint32_t compressed_size; /* Bytes 8-11: Tamaño del payload comprimido */
    uint8_t  algorithm;       /* Byte  12:   Algoritmo (RLE=0, Huffman=1) */
    uint8_t  reserved[3];     /* Bytes 13-15: Reservado para alineación futura */
    uint32_t checksum;        /* Bytes 16-19: CRC32 simple del payload */
} FileHeader;

/*
 * Verifica en tiempo de compilación que el struct mide exactamente 20 bytes.
 * Si no es así, el compilador lanza un error — útil para detectar padding.
 */
_Static_assert(sizeof(FileHeader) == 20, "FileHeader debe ser exactamente 20 bytes (sin padding)");

#endif /* FORMAT_H */
