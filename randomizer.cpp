#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cstring>
#include <math.h> 
#include <chrono> 
#include <iostream>

// --- CAMBIO 1: La estructura de datos ---
// Ya no es un "Item" con peso y valor.
// Es un "Cliente" con coordenadas (x, y) y una "demanda".
typedef struct {
    int x;
    int y;
    int demanda;
} Cliente;

void generar_archivo(const char* nombre_archivo, int cantidad_clientes,
                     int cantidad_clusters, int coord_min, int coord_max,
                     int demanda_min, int demanda_max) {
    
    // --- CAMBIO 2: Generar datos en memoria primero ---
    // Necesitamos la DEMANDA TOTAL antes de escribir el archivo,
    // para poder calcular una capacidad de cluster razonable.
    
    Cliente* clientes = (Cliente*)malloc(cantidad_clientes * sizeof(Cliente));
    if (clientes == NULL) {
        printf("Error: No se pudo asignar memoria\n");
        return;
    }
    
    int suma_total_demandas = 0;
    
    for (int i = 0; i < cantidad_clientes; i++) {
        // Generar coordenadas (reemplaza 'valor')
        clientes[i].x = coord_min + rand() % (coord_max - coord_min + 1);
        clientes[i].y = coord_min + rand() % (coord_max - coord_min + 1);
        
        // Generar demanda (reemplaza 'peso')
        clientes[i].demanda = demanda_min + rand() % (demanda_max - demanda_min + 1);
        
        suma_total_demandas += clientes[i].demanda;
    }
    
    // --- CAMBIO 3: Calcular la capacidad del cluster y el depósito ---
    
    // Calculamos una capacidad un 25% superior a la media estricta.
    // Esto hace que el problema sea factible pero ajustado.
    int capacidad_cluster = (int)ceil((double)suma_total_demandas / (double)cantidad_clusters * 1.25);
    
    // Ponemos el depósito (almacén) en el centro de las coordenadas.
    int depot_x = (coord_min + coord_max) / 2;
    int depot_y = (coord_min + coord_max) / 2;

    // --- CAMBIO 4: Escribir el archivo con el formato CCP ---
    
    FILE* archivo = fopen(nombre_archivo, "w");
    if (archivo == NULL) {
        printf("Error: No se pudo crear el archivo %s\n", nombre_archivo);
        free(clientes);
        return;
    }
    
    // Escribir encabezado con los datos principales
    fprintf(archivo, "# Instancia para Capacitated Clustering Problem (CCP)\n");
    fprintf(archivo, "CANTIDAD_CLIENTES %d\n", cantidad_clientes);
    fprintf(archivo, "CANTIDAD_CLUSTERS %d\n", cantidad_clusters);
    fprintf(archivo, "CAPACIDAD_CLUSTER %d\n\n", capacidad_cluster);
    
    // Escribir el depósito (ID 0)
    fprintf(archivo, "# Deposito Central (ID X Y)\n");
    fprintf(archivo, "0 %d %d\n\n", depot_x, depot_y);
    
    // Escribir la lista de clientes (IDs 1-N)
    fprintf(archivo, "# Lista de Clientes (ID X Y DEMANDA)\n");
    for (int i = 0; i < cantidad_clientes; i++) {
        fprintf(archivo, "%d %d %d %d\n",
                i + 1, // ID (1-based)
                clientes[i].x,
                clientes[i].y,
                clientes[i].demanda);
    }
    
    fclose(archivo);
    
    // --- CAMBIO 5: Mostrar las nuevas estadísticas ---
    printf("Archivo '%s' creado exitosamente!\n", nombre_archivo);
    printf("Clientes generados: %d\n", cantidad_clientes);
    printf("Clusters a formar: %d\n", cantidad_clusters);
    printf("Rango de coordenadas: [%d, %d]\n", coord_min, coord_max);
    printf("Rango de demandas: [%d, %d]\n", demanda_min, demanda_max);
    printf("Suma total de demandas: %d\n", suma_total_demandas);
    printf("Capacidad calculada por cluster: %d\n", capacidad_cluster);
    
    free(clientes);
}

void mostrar_ayuda() {
    printf("\nUso del programa:\n");
    printf("./generador_ccp [clientes] [clusters] [archivo] [coord_min] [coord_max] [demanda_min] [demanda_max]\n\n");
    printf("Parámetros:\n");
    printf("  clientes       : Número de clientes a generar\n");
    printf("  clusters       : Número de clusters (camionetas)\n");
    printf("  archivo_salida : Nombre del archivo (ej: instancia.txt)\n");
    printf("  coord_min      : Coordenada mínima (opcional, default: 0)\n");
    printf("  coord_max      : Coordenada máxima (opcional, default: 100)\n");
    printf("  demanda_min    : Demanda mínima (opcional, default: 1)\n");
    printf("  demanda_max    : Demanda máxima (opcional, default: 20)\n\n");
    printf("Ejemplos:\n");
    printf("  ./generador_ccp 50 5 instancia_01.txt\n");
    printf("  ./generador_ccp 100 10 datos.txt 0 1000 5 50\n");
}

int main(int argc, char* argv[]) {
    srand((unsigned int)time(NULL));
    auto start = std::chrono::high_resolution_clock::now();

    // --- CAMBIO 6: Actualizar parseo de argumentos ---
    if (argc < 4) {
        printf("Generador de datos para el problema de Clustering Capacitado (CCP)\n");
        mostrar_ayuda();
        return 1;
    }
    
    // Parámetros obligatorios
    int cantidad_clientes = atoi(argv[1]);
    int cantidad_clusters = atoi(argv[2]);
    char* nombre_archivo = argv[3];
    
    // Parámetros opcionales con valores por defecto
    int coord_min = 0, coord_max = 100;
    int demanda_min = 1, demanda_max = 20;
    
    if (argc >= 6) {
        coord_min = atoi(argv[4]);
        coord_max = atoi(argv[5]);
    }
    
    if (argc >= 8) {
        demanda_min = atoi(argv[6]);
        demanda_max = atoi(argv[7]);
    }
    
    // Validar parámetros
    if (cantidad_clientes <= 0 || cantidad_clusters <= 0) {
        printf("Error: La cantidad de clientes y clusters debe ser mayor a 0\n");
        return 1;
    }
    
    if (coord_min > coord_max || demanda_min > demanda_max) {
        printf("Error: Los valores mínimos no pueden ser mayores a los máximos\n");
        return 1;
    }
    
    // Generar archivo
    generar_archivo(nombre_archivo, cantidad_clientes, cantidad_clusters,
                    coord_min, coord_max, demanda_min, demanda_max);

    // FINAL DEL TEMPORIZADOR
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duration = end - start;
    
    // Imprimir el resultado
    std::cout << "\nTiempo de generación: " << duration.count() << " segundos" << std::endl;
    
    return 0;
}