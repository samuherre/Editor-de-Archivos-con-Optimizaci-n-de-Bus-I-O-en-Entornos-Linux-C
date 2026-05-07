#ifndef IO_H
#define IO_H

#include "format.h"
#include <stddef.h>
#include <sys/types.h>   /* ssize_t */

/*
 * io.h — I/O directa al kernel usando syscalls POSIX
 *
 * NUNCA usamos fopen/fwrite/fprintf (stdio.h).
 * Usamos open/read/write de <fcntl.h> y <unistd.h>.
 *
 * ¿Por qué importa el tamaño del bloque?
 *   El disco físico opera en sectores de 512B o 4096B (4KB).
 *   El kernel agrupa accesos en páginas de 4096B (PAGE_SIZE).
 *   Si haces write() de 1 byte a la vez, cada llamada es un
 *   "context switch" User→Kernel→User. Con bloques de 4KB
 *   reduces esos context switches drásticamente (medible con strace).
 */

#define PAGE_SIZE_BYTES 4096   /* Tamaño de página del kernel Linux */

/*
 * Guarda el texto en un archivo con formato binario comprimido.
 *   - Comprime 'text' de 'text_len' bytes en RAM (User Space)
 *   - Construye el FileHeader
 *   - Hace write() en un solo bloque (o múltiplos de PAGE_SIZE)
 *
 * Retorna 0 si OK, -1 si error.
 */
int save_file(const char *path, const char *text, size_t text_len);

/*
 * Carga un archivo en formato binario comprimido.
 *   - Lee el FileHeader
 *   - Verifica magic number y checksum
 *   - Descomprime el payload en RAM
 *   - Retorna el texto en 'out_text' (caller debe hacer free)
 *
 * Retorna el tamaño del texto descomprimido, o -1 si error.
 */
ssize_t load_file(const char *path, char **out_text);

/*
 * Versión alternativa usando mmap en lugar de write.
 * Para el benchmark: compara tiempo y syscalls de save_file vs save_file_mmap.
 */
int save_file_mmap(const char *path, const char *text, size_t text_len);

int save_rich_file(const char *path, const char *text, size_t text_len,
                   const StyleEntry *styles, uint16_t style_count);

ssize_t load_rich_file(const char *path, char **out_text,
                        StyleEntry **out_styles, uint16_t *out_style_count);

#endif /* IO_H */
