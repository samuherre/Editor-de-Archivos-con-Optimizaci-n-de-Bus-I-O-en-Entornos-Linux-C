#include "editor.h"
#include "io.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * main.c — Menú principal del editor de texto
 *
 * Interfaz simple por consola. El flujo es:
 *   1. Crear/cargar texto en un GapBuffer (en RAM)
 *   2. Editar (insertar, borrar, mover cursor)
 *   3. Guardar → compresión en RAM → write() al disco
 */

#define MAX_PATH 256

static void print_menu(void) {
    printf("\n=== EDITOR DE ARCHIVOS (OS Project) ===\n");
    printf("  [i] Insertar texto\n");
    printf("  [d] Borrar carácter (backspace)\n");
    printf("  [l] Leer/ver texto actual\n");
    printf("  [s] Guardar archivo (write + compresión)\n");
    printf("  [m] Guardar con mmap\n");
    printf("  [o] Abrir archivo\n");
    printf("  [q] Salir\n");
    printf("Opción: ");
}

static void print_text(const GapBuffer *gb) {
    size_t len;
    char *text = gap_get_text(gb, &len);
    if (!text) return;

    printf("\n--- Texto actual (%zu chars) ---\n", len);
    printf("%s\n", text);
    printf("--- Cursor en posición %zu ---\n", gb->gap_start);
    free(text);
}

int main(void) {
    GapBuffer gb;
    char path[MAX_PATH] = {0};

    if (gap_init(&gb) != 0) {
        fprintf(stderr, "Error inicializando editor\n");
        return 1;
    }

    printf("Ruta del archivo (Enter para 'archivo.ed'): ");
    fgets(path, MAX_PATH, stdin);
    path[strcspn(path, "\n")] = '\0';
    if (strlen(path) == 0) {
        strncpy(path, "archivo.ed", MAX_PATH - 1);
    }

    int running = 1;
    char opcion;

    while (running) {
        print_menu();
        scanf(" %c", &opcion);
        getchar(); /* consumir newline */

        switch (opcion) {

        case 'i': {
            printf("Texto a insertar (Enter para terminar):\n");
            char linea[1024];
            fgets(linea, sizeof(linea), stdin);
            /* Insertar cada carácter al GapBuffer */
            for (size_t i = 0; i < strlen(linea); i++) {
                if (gap_insert(&gb, linea[i]) != 0) {
                    fprintf(stderr, "Error insertando carácter\n");
                    break;
                }
            }
            printf("[OK] Texto insertado.\n");
            break;
        }

        case 'd':
            gap_delete_left(&gb);
            printf("[OK] Carácter borrado.\n");
            break;

        case 'l':
            print_text(&gb);
            break;

        case 's': {
            size_t len;
            char *text = gap_get_text(&gb, &len);
            if (!text) { fprintf(stderr, "Error obteniendo texto\n"); break; }

            printf("[Guardando con write() en '%s'...]\n", path);
            if (save_file(path, text, len) == 0) {
                printf("[OK] Archivo guardado.\n");
            } else {
                fprintf(stderr, "[ERROR] Fallo al guardar.\n");
            }
            free(text);
            break;
        }

        case 'm': {
            size_t len;
            char *text = gap_get_text(&gb, &len);
            if (!text) { fprintf(stderr, "Error obteniendo texto\n"); break; }

            char mmap_path[MAX_PATH];
            snprintf(mmap_path, MAX_PATH, "%s.mmap", path);
            printf("[Guardando con mmap() en '%s'...]\n", mmap_path);
            if (save_file_mmap(mmap_path, text, len) == 0) {
                printf("[OK] Archivo guardado con mmap.\n");
            } else {
                fprintf(stderr, "[ERROR] Fallo al guardar con mmap.\n");
            }
            free(text);
            break;
        }

        case 'o': {
            char *text = NULL;
            printf("[Abriendo '%s'...]\n", path);
            ssize_t len = load_file(path, &text);
            if (len < 0) {
                fprintf(stderr, "[ERROR] No se pudo abrir el archivo.\n");
                break;
            }
            /* Reemplazar contenido del GapBuffer */
            gap_free(&gb);
            gap_init(&gb);
            for (ssize_t i = 0; i < len; i++) {
                gap_insert(&gb, text[i]);
            }
            free(text);
            printf("[OK] Archivo cargado. %zd caracteres.\n", len);
            break;
        }

        case 'q':
            running = 0;
            printf("Saliendo...\n");
            break;

        default:
            printf("Opción no reconocida.\n");
        }
    }

    /* Liberar memoria antes de salir — verificable con valgrind */
    gap_free(&gb);
    return 0;
}
