#!/bin/bash
# Autor: Jonathan Tubac
# Curso: CC3086 - Programación de Microprocesadores
# Fecha: 07/09/2025
# Propósito: Ejecutar todas las prácticas del Lab06 varias veces y guardar throughput en CSV.

BIN=bin
DATA_DIR=data
OUT=$DATA_DIR/results.csv
REPS=5   # número de repeticiones por prueba

# Crear carpeta data si no existe
mkdir -p $DATA_DIR

# Encabezado del CSV
echo "Programa,Parametros,Repeticion,Throughput_ops" > $OUT

# Función auxiliar
run_and_log() {
    prog=$1
    params=$2
    echo ">>> Ejecutando $prog $params ($REPS repeticiones)"
    total_thr=0
    for ((i=1; i<=REPS; i++)); do
        echo "Ejecución $i..."
        res=$($BIN/$prog $params 2>&1)
        echo "Salida: $res"  # Depuración
        thr=$(echo "$res" | grep -o "throughput=[0-9]+(\.[0-9]+)?" | grep -o "[0-9]+(\.[0-9]+)?" | tail -n1)
        if [ -z "$thr" ]; then
            thr=0
            echo "  [$i] $prog $params -> No se encontró throughput, asignado 0"
        else
            echo "  [$i] $prog $params -> $thr ops/s"
        fi
        echo "$prog,\"$params\",$i,$thr" >> $OUT
        total_thr=$(echo "$total_thr + $thr" | bc -l)
    done
    prom_thr=$(echo "$total_thr / $REPS" | bc -l)
    echo ">>> Promedio $prog $params = $prom_thr ops/s"
    echo "$prog,\"$params\",PROM,$prom_thr" >> $OUT
}

# -------- PRÁCTICA 1 --------
run_and_log p1_counter "4 1000000 naive"
run_and_log p1_counter "4 1000000 mutex"
run_and_log p1_counter "4 1000000 sharded"
run_and_log p1_counter "4 1000000 atomic"

# -------- PRÁCTICA 2 --------
run_and_log p2_ring "2 2 50000"

# -------- PRÁCTICA 3 --------
run_and_log p3_rw "4 200000 90 rw"
run_and_log p3_rw "4 200000 90 mutex"

# -------- PRÁCTICA 4 --------
run_and_log p4_deadlock "" 

# -------- PRÁCTICA 5 --------
run_and_log p5_pipeline ""

echo "✅ Resultados guardados en $OUT"