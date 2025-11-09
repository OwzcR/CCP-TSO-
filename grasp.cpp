#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <cmath>
#include <algorithm> 
#include <map>         
#include <limits>       
#include <chrono> 
#include <iostream>


// --- 1. DECLARACIONES ---

struct Cliente {
    int id;
    int x, y;
    int demanda;
};

struct Cluster {
    int id;
    int carga_actual = 0;
    std::vector<int> clientes_asignados;
};

// --- Variables Globales de la Instancia ---
int CANTIDAD_CLIENTES;
int CANTIDAD_CLUSTERS;
int CAPACIDAD_CLUSTER;
Cliente DEPOSITO;

// --- Contenedores de datos ---
std::vector<Cliente> lista_clientes;
std::vector<Cluster> solucion_actual;
std::map<int, Cliente> mapa_clientes; // ¡NUEVO! Directorio rápido

// --- 2. FUNCIONES DE LECTURA Y COSTO ---

/**
 * Función de utilidad para calcular la distancia euclidiana.
 */
double distancia(const Cliente& a, const Cliente& b) {
    return std::sqrt(std::pow(a.x - b.x, 2) + std::pow(a.y - b.y, 2));
}

/**
 * Función para leer el archivo de instancia (VERSIÓN ROBUSTA).
 */
bool leer_archivo(const std::string& nombre_archivo) {
    std::ifstream archivo(nombre_archivo);
    if (!archivo.is_open()) {
        std::cerr << "Error: No se pudo abrir el archivo " << nombre_archivo << std::endl;
        return false;
    }

    std::string linea;
    while (std::getline(archivo, linea)) {
        if (linea.empty() || linea[0] == '#') {
            continue;
        }
        std::stringstream ss(linea);
        std::string token;
        if (!(ss >> token)) {
            continue;
        }

        if (token == "CANTIDAD_CLIENTES") {
            ss >> CANTIDAD_CLIENTES;
        } else if (token == "CANTIDAD_CLUSTERS") {
            ss >> CANTIDAD_CLUSTERS;
        } else if (token == "CAPACIDAD_CLUSTER") {
            ss >> CAPACIDAD_CLUSTER;
        } else {
            try {
                int id = std::stoi(token);
                int x, y;
                if (id == 0) {
                    ss >> DEPOSITO.x >> DEPOSITO.y;
                    DEPOSITO.id = 0;
                    DEPOSITO.demanda = 0;
                } else {
                    int demanda;
                    ss >> x >> y >> demanda;
                    Cliente c = {id, x, y, demanda};
                    lista_clientes.push_back(c);
                    mapa_clientes[id] = c; // ¡NUEVO! Poblar el mapa
                }
            } catch (const std::invalid_argument&) {}
        }
    }
    archivo.close();

    if (CANTIDAD_CLIENTES == 0 || CANTIDAD_CLUSTERS == 0 || CAPACIDAD_CLUSTER == 0) {
        std::cerr << "Error: No se pudieron leer los parámetros principales." << std::endl;
        return false;
    }
    if (lista_clientes.size() != (size_t)CANTIDAD_CLIENTES) {
        std::cerr << "Error: Se esperaban " << CANTIDAD_CLIENTES << " clientes, pero se leyeron " << lista_clientes.size() << std::endl;
        return false;
    }
    return true;
}

// --- ¡NUEVAS FUNCIONES DE COSTO AÑADIDAS! ---

/**
 * Función de utilidad para encontrar un Cliente por su ID.
 */
Cliente get_cliente_by_id(int id) {
    if (mapa_clientes.find(id) == mapa_clientes.end()) {
        std::cerr << "Error fatal: Cliente con ID " << id << " no encontrado en el mapa." << std::endl;
        return {0, 0, 0, 0}; 
    }
    return mapa_clientes.at(id);
}

/**
 * Calcula el centroide (punto X,Y promedio) de un cluster.
 */
Cliente calcular_centroid(const Cluster& cluster) {
    if (cluster.clientes_asignados.empty()) {
        return {0, 0, 0, 0}; // Devuelve un punto (0,0)
    }
    double suma_x = 0, suma_y = 0;
    for (int cliente_id : cluster.clientes_asignados) {
        Cliente c = get_cliente_by_id(cliente_id);
        suma_x += c.x;
        suma_y += c.y;
    }
    return {0, (int)(suma_x / cluster.clientes_asignados.size()), (int)(suma_y / cluster.clientes_asignados.size()), 0};
}

/**
 * Calcula el costo total de UN cluster (suma de distancias al centroid).
 */
double calcular_costo_cluster(const Cluster& cluster) {
    if (cluster.clientes_asignados.empty()) {
        return 0; // Un cluster vacío no tiene costo
    }
    Cliente centroid = calcular_centroid(cluster);
    double costo_total_cluster = 0;
    for (int cliente_id : cluster.clientes_asignados) {
        costo_total_cluster += distancia(get_cliente_by_id(cliente_id), centroid);
    }
    return costo_total_cluster;
}

/**
 * Calcula el costo total de la SOLUCIÓN COMPLETA.
 */
double calcular_costo_total(const std::vector<Cluster>& solucion) {
    double costo_total = 0;
    for (const auto& cluster : solucion) {
        costo_total += calcular_costo_cluster(cluster);
    }
    return costo_total;
}

// --- 3. CONSTRUCCIÓN Y SORTING ---

/**
 * Función de comparación para ordenar clientes por demanda (mayor a menor).
 */
bool compararPorDemanda(const Cliente& a, const Cliente& b) {
    return a.demanda > b.demanda;
}

/**
 * Construye una solución inicial usando una heurística "First Fit".
 */
void construir_solucion_greedy() {
    solucion_actual.clear();
    for (int i = 0; i < CANTIDAD_CLUSTERS; ++i) {
        solucion_actual.push_back({i});
    }

    for (const auto& cliente : lista_clientes) {
        bool asignado = false;
        for (auto& cluster : solucion_actual) {
            if (cluster.carga_actual + cliente.demanda <= CAPACIDAD_CLUSTER) {
                cluster.clientes_asignados.push_back(cliente.id);
                cluster.carga_actual += cliente.demanda;
                asignado = true;
                break;
            }
        }
        if (!asignado) {
            std::cout << "  -> Advertencia: Cliente " << cliente.id << " (demanda: " << cliente.demanda << ") no pudo ser asignado." << std::endl;
        }
    }
}

// --- 4. FUNCIONES DE SALIDA (MODIFICADAS) ---

/**
 * Muestra la solución generada (MODIFICADA para incluir costo).
 */
void imprimir_solucion(const std::vector<Cluster>& solucion) {
    std::cout << "\n--- Solucion Greedy Generada ---" << std::endl;
    int clientes_asignados_total = 0;

    for (const auto& cluster : solucion) {
        std::cout << "Cluster " << cluster.id << ": ";
        std::cout << "Carga = " << cluster.carga_actual << "/" << CAPACIDAD_CLUSTER;
        std::cout << " (Clientes: " << cluster.clientes_asignados.size() << ")" << std::endl;
        clientes_asignados_total += cluster.clientes_asignados.size();
    }
    
    double costo_final_total = calcular_costo_total(solucion); // ¡MODIFICADO!
    
    std::cout << "-----------------------------------" << std::endl;
    std::cout << "Clientes Asignados: " << clientes_asignados_total << "/" << CANTIDAD_CLIENTES << std::endl;
    std::cout << "Costo Total (Distancia): " << costo_final_total << std::endl;
}

/**
 * ¡NUEVA! Guarda la solución actual en un archivo de texto simple.
 */
void guardar_solucion_en_archivo(const std::string& nombre_archivo, const std::vector<Cluster>& solucion) {
    std::ofstream archivo_salida(nombre_archivo);
    if (!archivo_salida.is_open()) {
        std::cerr << "Error: No se pudo crear el archivo de solucion " << nombre_archivo << std::endl;
        return;
    }

    double costo = calcular_costo_total(solucion);
    
    archivo_salida << "# Solucion inicial para CCP" << std::endl;
    archivo_salida << "COSTO_INICIAL " << costo << std::endl;
    archivo_salida << "# Formato: CLUSTER [ID_Cluster] [Lista de IDs de clientes]" << std::endl;

    for (const auto& cluster : solucion) {
        archivo_salida << "CLUSTER " << cluster.id;
        for (int cliente_id : cluster.clientes_asignados) {
            archivo_salida << " " << cliente_id;
        }
        archivo_salida << std::endl;
    }

    archivo_salida.close();
    std::cout << "\nSolucion inicial guardada en '" << nombre_archivo << "' con costo: " << costo << std::endl;
}


// --- 5. FUNCIÓN MAIN (MODIFICADA) ---

int main(int argc, char* argv[]) {
    auto start = std::chrono::high_resolution_clock::now();
    if (argc < 3) {
        std::cerr << "Uso: " << argv[0] << " <archivo_instancia.txt> <archivo_solucion_salida.txt>" << std::endl;
        return 1;
    }

    std::string nombre_archivo_instancia = argv[1];
    std::string nombre_archivo_solucion = argv[2]; // ¡NUEVO!

    std::cout << "--- Constructor Greedy CCP ---" << std::endl;

    // 1. Leer datos
    if (!leer_archivo(nombre_archivo_instancia)) {
        return 1;
    }
    std::cout << "Instancia '" << nombre_archivo_instancia << "' leida correctamente." << std::endl;
    std::cout << "Clientes: " << CANTIDAD_CLIENTES << ", Clusters: " << CANTIDAD_CLUSTERS << ", Capacidad: " << CAPACIDAD_CLUSTER << std::endl;

    // 2. Sorting
    std::sort(lista_clientes.begin(), lista_clientes.end(), compararPorDemanda);
    std::cout << "Clientes ordenados por demanda (mayor a menor)." << std::endl;
    
    // 3. Greedy Function
    construir_solucion_greedy();
    
    // 4. Imprimir resultado en consola
    imprimir_solucion(solucion_actual);

    // 5. ¡NUEVO! Guardar resultado en archivo
    guardar_solucion_en_archivo(nombre_archivo_solucion, solucion_actual);

    // FINAL DEL TEMPORIZADOR
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duration = end - start;

    // Imprimir el resultado
    std::cout << "Tiempo de construcción (Greedy): " << duration.count() << " segundos" << std::endl;

    return 0;
}