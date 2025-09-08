#!/bin/bash
# Autor: Tu Nombre
# Curso: CC3086 - Programación de Microprocesadores
# Fecha: 2025
# Propósito: Ejecutar todas las prácticas del Lab06 varias veces y guardar tiempos en CSV.

BIN=bin
DATA_DIR=data
OUT=$DATA_DIR/results.csv
REPS=5   # número de repeticiones por prueba

# Crear carpeta data si no existe
mkdir -p $DATA_DIR

# Encabezado del CSV
echo "Programa,Parametros,Repeticion,Tiempo_s" > $OUT

# Función auxiliar
run_and_log() {
    prog=$1
    params=$2
    echo ">>> Ejecutando $prog $params ($REPS repeticiones)"
    total=0
    for ((i=1;i<=REPS;i++)); do
        res=$($BIN/$prog $params 2>&1)
        tiempo=$(echo "$res" | grep -Eo "[0-9]+\.[0-9]+ s" | tail -n1 | cut -d' ' -f1)
        echo "  [$i] $prog $params -> $tiempo s"
        echo "$prog,\"$params\",$i,$tiempo" >> $OUT
        total=$(echo "$total + $tiempo" | bc -l)
    done
    prom=$(echo "$total / $REPS" | bc -l)
    echo ">>> Promedio $prog $params = $prom s"
    echo "$prog,\"$params\",PROM,$prom" >> $OUT
}

# -------- PRÁCTICA 1 --------
run_and_log p1_counter "4 1000000"
run_and_log p1_counter "8 1000000"

# -------- PRÁCTICA 2 --------
run_and_log p2_ring ""

# -------- PRÁCTICA 3 --------
run_and_log p3_rw ""

# -------- PRÁCTICA 4 --------
run_and_log p4_deadlock ""

# -------- PRÁCTICA 5 --------
run_and_log p5_pipeline ""

echo "✅ Resultados guardados en $OUT"
