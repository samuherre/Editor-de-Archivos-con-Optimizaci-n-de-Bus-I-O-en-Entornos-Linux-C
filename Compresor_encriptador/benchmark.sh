#!/bin/bash
# benchmark.sh — Script de profiling para el informe
# Uso: ./benchmark.sh
#
# Genera un archivo de prueba, lo guarda con el editor, y mide:
#   - Número de syscalls (strace -c)
#   - Tiempo CPU user/sys/real (time)
#   - Tamaño antes y después de comprimir

EDITOR=./editor
TESTFILE=/tmp/test_input.txt
OUTFILE=/tmp/test.ed

echo "======================================"
echo "  BENCHMARK DE RENDIMIENTO I/O"
echo "======================================"

# 1. Generar archivo de prueba con texto repetitivo (comprime bien con RLE)
echo "[1] Generando archivo de prueba..."
python3 -c "
import random, string
# Texto con mucha repetición para demostrar compresión RLE
texto = 'A' * 5000 + 'B' * 3000 + 'HOLA MUNDO ' * 1000 + 'C' * 2000
print(texto)
" > $TESTFILE

SIZE_ORIGINAL=$(wc -c < $TESTFILE)
echo "    Tamaño original: $SIZE_ORIGINAL bytes"

# 2. Crear input interactivo para el editor
echo "[2] Preparando input del editor..."
cat > /tmp/editor_input.txt << 'EOF'
archivo_test
i
AAAAAABBBBBCCCCDDDDDDEEEEEEEEFFFFFFFFGG
s
q
EOF

# 3. Correr con strace para contar syscalls
echo ""
echo "[3] Conteo de syscalls (strace -c):"
echo "--- write() clásico (sin compresión, 1 byte a la vez) ---"

# Simular el caso malo: escribir byte a byte (solo para comparación teórica)
python3 -c "
import os, time
path = '/tmp/clasico.txt'
texto = 'AAAAAABBBBBCCCCDDDDDDEEEEEEEEFFFFFFFFGG' * 100
fd = os.open(path, os.O_WRONLY | os.O_CREAT | os.O_TRUNC, 0o644)
t0 = time.perf_counter()
for byte in texto.encode():
    os.write(fd, bytes([byte]))   # 1 byte a la vez = muchos context switches
os.close(fd)
t1 = time.perf_counter()
print(f'Tiempo escritura clásica (1 byte): {(t1-t0)*1000:.2f} ms')
print(f'Tamaño en disco: {os.path.getsize(path)} bytes (texto plano)')
"

echo ""
echo "--- Nuestro editor (compresión + write alineado) ---"
strace -c -e trace=write,read,open,mmap,close \
    sh -c "echo 'archivo_test
i
$(python3 -c "print(\"AAAAAABBBBBCCCCDDDDDDEEEEEEEEFFFFFFFFGG\" * 100)")
s
q' | $EDITOR" 2>&1 | tail -20

# 4. Medir tiempo con 'time'
echo ""
echo "[4] Medición de tiempo (time):"
echo "--- Enfoque propuesto (compresión + write en bloque) ---"
{ time echo 'archivo_bench
i
AAAAAAAAAAAABBBBBBBBCCCCCCCCDDDDDDDD
s
q' | $EDITOR ; } 2>&1

# 5. Comparar tamaños
echo ""
echo "[5] Comparación de tamaños:"
if [ -f "archivo_bench.ed" ]; then
    SIZE_COMP=$(wc -c < archivo_bench.ed)
    echo "    Texto plano estimado: ~36 bytes"
    echo "    Archivo comprimido:   $SIZE_COMP bytes (incluye header de 20 bytes)"
fi

echo ""
echo "[6] Verificar integridad con valgrind:"
echo "    Ejecutar: valgrind --leak-check=full ./editor"
echo ""
echo "======================================"
echo "  FIN DEL BENCHMARK"
echo "======================================"
