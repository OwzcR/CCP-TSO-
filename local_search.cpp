#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <sstream>
#include <cmath>      
#include <map>   
#include <limits>     
#include <cassert>     
#include <chrono> 
#include <iostream>

// --- 1. DECLARACIONES ---

struct Cliente {
    int id;
    int x, y;
    int demanda;
    
    // Pre-calcular el cuadrado de sus coordenadas para el costo
    double x_sq; // x*x
    double y_sq; // y*y
};

struct Cluster {
    int id;
    int carga_actual = 0;
    std::vector<int> clientes_asignados;
    
    // --- CACHÉ PARA CÁLCULO DELTA O(1) ---
    // En lugar de guardar el costo, guardamos los "acumuladores"
    // que nos permiten CALCULAR el costo y el delta en O(1).
    
    double sum_x = 0.0;     // Suma de todas las 'x' de clientes
    double sum_y = 0.0;     // Suma de todas las 'y' de clientes
    double sum_x_sq = 0.0;  // Suma de todas las 'x*x' de clientes
    double sum_y_sq = 0.0;  // Suma de todas las 'y*y' de clientes
    int num_clientes = 0; // Cuántos clientes hay
};

// --- Variables Globales ---
int CANTIDAD_CLIENTES = 0;
int CANTIDAD_CLUSTERS = 0;
int CAPACIDAD_CLUSTER = 0;
Cliente DEPOSITO;

std::map<int, Cliente> mapa_clientes; // Directorio rápido
std::vector<Cluster> solucion_actual; // Nuestra solución

// --- 2. FUNCIONES DE COSTO (AHORA CON DELTA O(1)) ---

/**
 * ¡NUEVO! Calcula el costo de un cluster (Suma de Distancias al Cuadrado)
 * usando solo los acumuladores de la caché.
 * Esta es la "fórmula mágica" que hace el cálculo O(1).
 */
double calcular_costo_cluster_cache(const Cluster& cluster) {
    if (cluster.num_clientes == 0) {
        return 0.0;
    }
    double n = static_cast<double>(cluster.num_clientes);
    double costo_x = cluster.sum_x_sq - (cluster.sum_x * cluster.sum_x) / n;
    double costo_y = cluster.sum_y_sq - (cluster.sum_y * cluster.sum_y) / n;
    return costo_x + costo_y;
}

/**
 * ¡NUEVO! Añade un cliente a la caché de un cluster. O(1)
 */
void cache_add_cliente(Cluster& cluster, const Cliente& c) {
    cluster.sum_x += c.x;
    cluster.sum_y += c.y;
    cluster.sum_x_sq += c.x_sq;
    cluster.sum_y_sq += c.y_sq;
    cluster.num_clientes++;
    cluster.carga_actual += c.demanda;
}

/**
 * ¡NUEVO! Quita un cliente de la caché de un cluster. O(1)
 */
void cache_remove_cliente(Cluster& cluster, const Cliente& c) {
    cluster.sum_x -= c.x;
    cluster.sum_y -= c.y;
    cluster.sum_x_sq -= c.x_sq;
    cluster.sum_y_sq -= c.y_sq;
    cluster.num_clientes--;
    cluster.carga_actual -= c.demanda;
}

/**
 * ¡NUEVO! Calcula el costo total de la solución sumando los costos
 * de la caché de cada cluster.
 */
double calcular_costo_total(const std::vector<Cluster>& solucion) {
    double costo_total = 0.0;
    for (const auto& cluster : solucion) {
        costo_total += calcular_costo_cluster_cache(cluster);
    }
    return costo_total;
}

/**
 * Función de utilidad para encontrar un Cliente por su ID.
 */
Cliente get_cliente_by_id(int id) {
    // assert() es mejor que 'find' aquí porque si no lo encuentra,
    // es un error de programación que debe parar la ejecución.
    return mapa_clientes.at(id);
}


// --- 3. FUNCIONES DE LECTURA (MODIFICADAS) ---

/**
 * Lee el archivo de INSTANCIA (modificado para pre-calcular cuadrados)
 */
bool leer_archivo_instancia(const std::string& nombre_archivo) {
    std::ifstream archivo(nombre_archivo);
    if (!archivo.is_open()) {
        std::cerr << "Error: No se pudo abrir el archivo de instancia " << nombre_archivo << std::endl;
        return false;
    }
    std::string linea;
    while (std::getline(archivo, linea)) {
        if (linea.empty() || linea[0] == '#') continue;
        std::stringstream ss(linea);
        std::string token;
        if (!(ss >> token)) continue;
        if (token == "CANTIDAD_CLIENTES") ss >> CANTIDAD_CLIENTES;
        else if (token == "CANTIDAD_CLUSTERS") ss >> CANTIDAD_CLUSTERS;
        else if (token == "CAPACIDAD_CLUSTER") ss >> CAPACIDAD_CLUSTER;
        else {
            try {
                int id = std::stoi(token);
                int x, y;
                if (id == 0) {
                    ss >> DEPOSITO.x >> DEPOSITO.y;
                    DEPOSITO.id = 0; DEPOSITO.demanda = 0;
                } else {
                    int demanda;
                    ss >> x >> y >> demanda;
                    // ¡MODIFICADO! Pre-calculamos los cuadrados
                    Cliente c = {id, x, y, demanda, (double)x * x, (double)y * y};
                    mapa_clientes[id] = c; // Guardar en el mapa
                }
            } catch (const std::invalid_argument&) {}
        }
    }
    archivo.close();
    if (mapa_clientes.size() != (size_t)CANTIDAD_CLIENTES || CANTIDAD_CLIENTES == 0) {
         std::cerr << "Error: No se leyeron correctamente los datos de la instancia." << std::endl;
         return false;
    }
    return true;
}

/**
 * Lee el archivo de SOLUCIÓN (modificado para inicializar la caché)
 */
bool leer_archivo_solucion(const std::string& nombre_archivo, std::vector<Cluster>& solucion) {
    std::ifstream archivo(nombre_archivo);
    if (!archivo.is_open()) {
        std::cerr << "Error: No se pudo abrir el archivo de solucion " << nombre_archivo << std::endl;
        return false;
    }

    // Inicializar clusters vacíos
    solucion.clear();
    for (int i = 0; i < CANTIDAD_CLUSTERS; ++i) {
        solucion.push_back({i}); // id, carga=0, clientes={}, etc.
    }

    std::string linea;
    double costo_inicial_leido = 0;

    while (std::getline(archivo, linea)) {
        if (linea.empty() || linea[0] == '#') continue;
        std::stringstream ss(linea);
        std::string token;
        ss >> token;

        if (token == "COSTO_INICIAL") {
            ss >> costo_inicial_leido;
        } else if (token == "CLUSTER") {
            int cluster_id, cliente_id;
            ss >> cluster_id;
            
            // Asignar clientes al cluster correspondiente
            Cluster& cluster = solucion[cluster_id];
            
            while (ss >> cliente_id) {
                Cliente c = get_cliente_by_id(cliente_id);
                cluster.clientes_asignados.push_back(cliente_id);
                // ¡IMPORTANTE! Inicializamos la caché por primera vez
                cache_add_cliente(cluster, c);
            }
        }
    }
    archivo.close();
    
    // Ahora, calculamos el costo inicial nosotros mismos, usando la nueva fórmula
    double costo_calculado = calcular_costo_total(solucion);
    std::cout << "Solucion inicial leida de '" << nombre_archivo << "'." << std::endl;
    std::cout << "(Costo antiguo en archivo era: " << costo_inicial_leido << ")" << std::endl;
    std::cout << "Costo INICIAL (con dist-sq): " << costo_calculado << std::endl;

    return true;
}


// --- 4. BÚSQUEDA LOCAL (AHORA SÍ ES RÁPIDA) ---

/**
 * ¡REESCRITO! Ahora usa el 'Move' con cálculo Delta O(1).
 */
bool aplicar_busqueda_local_move(std::vector<Cluster>& solucion) {
    for (size_t i = 0; i < solucion.size(); ++i) { // Cluster Origen (A)
        // Usamos un índice 'idx_c1' para poder borrarlo de forma segura
        for (size_t idx_c1 = 0; idx_c1 < solucion[i].clientes_asignados.size(); ++idx_c1) {
            
            Cliente c1 = get_cliente_by_id(solucion[i].clientes_asignados[idx_c1]);

            for (size_t j = 0; j < solucion.size(); ++j) { // Cluster Destino (B)
                if (i == j) continue;

                // 1. Chequeo de Factibilidad (Capacidad)
                if (solucion[j].carga_actual + c1.demanda > CAPACIDAD_CLUSTER) {
                    continue; 
                }

                // 2. Chequeo de Mejora (Costo) - ¡CÁLCULO DELTA O(1)!
                
                // Costo actual de los dos clusters
                double costo_actual_par = calcular_costo_cluster_cache(solucion[i]) +
                                          calcular_costo_cluster_cache(solucion[j]);

                // Simular el 'move' en la caché
                cache_remove_cliente(solucion[i], c1);
                cache_add_cliente(solucion[j], c1);

                // Costo nuevo de los dos clusters
                double costo_nuevo_par = calcular_costo_cluster_cache(solucion[i]) +
                                         calcular_costo_cluster_cache(solucion[j]);
                
                // --- 3. Aplicar o Revertir ---
                if (costo_nuevo_par < costo_actual_par - 1e-6) {
                    // ¡MEJORA! El 'move' es permanente.
                    // Actualizamos el vector de clientes.
                    solucion[j].clientes_asignados.push_back(c1.id);
                    solucion[i].clientes_asignados.erase(solucion[i].clientes_asignados.begin() + static_cast<long>(idx_c1));
                    
                    return true; // Encontramos mejora, salir y reiniciar
                } else {
                    // No hubo mejora. Revertimos la caché.
                    cache_remove_cliente(solucion[j], c1);
                    cache_add_cliente(solucion[i], c1);
                }
            } // fin bucle cluster j
        } // fin bucle cliente c1
    } // fin bucle cluster i
    
    return false; // No se encontraron mejoras de 'Move'
}

/**
 * ¡REESCRITO! Ahora usa el 'Swap' con cálculo Delta O(1).
 */
bool aplicar_busqueda_local_swap(std::vector<Cluster>& solucion) {
    for (size_t i = 0; i < solucion.size(); ++i) { // Cluster A
        for (size_t j = i + 1; j < solucion.size(); ++j) { // Cluster B
            for (size_t idx_c1 = 0; idx_c1 < solucion[i].clientes_asignados.size(); ++idx_c1) { 
                for (size_t idx_c2 = 0; idx_c2 < solucion[j].clientes_asignados.size(); ++idx_c2) { 
                    
                    Cliente c1 = get_cliente_by_id(solucion[i].clientes_asignados[idx_c1]);
                    Cliente c2 = get_cliente_by_id(solucion[j].clientes_asignados[idx_c2]);

                    // 1. Chequeo de Factibilidad
                    if (solucion[i].carga_actual - c1.demanda + c2.demanda > CAPACIDAD_CLUSTER ||
                        solucion[j].carga_actual - c2.demanda + c1.demanda > CAPACIDAD_CLUSTER) {
                        continue;
                    }

                    // 2. Chequeo de Mejora (Costo) - ¡CÁLCULO DELTA O(1)!
                    double costo_actual_par = calcular_costo_cluster_cache(solucion[i]) + 
                                              calcular_costo_cluster_cache(solucion[j]);

                    // Simular el 'swap' en la caché
                    cache_remove_cliente(solucion[i], c1);
                    cache_add_cliente(solucion[i], c2);
                    cache_remove_cliente(solucion[j], c2);
                    cache_add_cliente(solucion[j], c1);

                    double costo_nuevo_par = calcular_costo_cluster_cache(solucion[i]) + 
                                             calcular_costo_cluster_cache(solucion[j]);

                    // 3. Aplicar o Revertir
                    if (costo_nuevo_par < costo_actual_par - 1e-6) {
                        // ¡MEJORA! El 'swap' es permanente.
                        // Actualizamos los vectores de clientes.
                        solucion[i].clientes_asignados[idx_c1] = c2.id;
                        solucion[j].clientes_asignados[idx_c2] = c1.id;
                        return true; // Salir y reiniciar
                    } else {
                        // No hubo mejora. Revertimos la caché.
                        cache_remove_cliente(solucion[i], c2);
                        cache_add_cliente(solucion[i], c1);
                        cache_remove_cliente(solucion[j], c1);
                        cache_add_cliente(solucion[j], c2);
                    }
                } // fin bucle c2
            } // fin bule c1
        } // fin bucle j
    } // fin bucle i

    return false; // No se encontraron mejoras de 'Swap'
}


/**
 * Función principal de Búsqueda Local (Orquestador).
 * (Idéntica a la anterior, pero ahora llama a las funciones rápidas)
 */
void aplicar_busqueda_local() {
    std::cout << "\nIniciando Búsqueda Local (Delta O(1))..." << std::endl;
    double costo_antes = calcular_costo_total(solucion_actual);
    int iteraciones_ls = 0;
    
    bool mejora_encontrada = true;

    while (mejora_encontrada) {
        iteraciones_ls++;
        mejora_encontrada = false; 

        if (aplicar_busqueda_local_move(solucion_actual)) {
            mejora_encontrada = true;
            continue; 
        }

        if (aplicar_busqueda_local_swap(solucion_actual)) {
            mejora_encontrada = true;
            continue; 
        }
    } 

    double costo_despues = calcular_costo_total(solucion_actual);
    std::cout << "Búsqueda Local terminada." << std::endl;
    std::cout << "Iteraciones de LS (ciclos completos): " << iteraciones_ls << std::endl;
    std::cout << "Costo ANTES (dist-sq): " << costo_antes << std::endl;
    std::cout << "Costo DESPUES (dist-sq): " << costo_despues << std::endl;
    std::cout << "Mejora: " << (costo_antes - costo_despues) << std::endl;
} 


// --- 5. FUNCIÓN MAIN (Orquestador) ---

int main(int argc, char* argv[]) {
    auto start = std::chrono::high_resolution_clock::now();
    if (argc < 3) {
        std::cerr << "Uso: " << argv[0] << " <archivo_instancia.txt> <archivo_solucion_entrada.txt>" << std::endl;
        return 1;
    }

    std::string nombre_archivo_instancia = argv[1];
    std::string nombre_archivo_solucion = argv[2];

    std::cout << "--- Optimizador Búsqueda Local (Delta O(1)) ---" << std::endl;

    if (!leer_archivo_instancia(nombre_archivo_instancia)) {
        return 1;
    }
    std::cout << "Instancia '" << nombre_archivo_instancia << "' leida." << std::endl;

    if (!leer_archivo_solucion(nombre_archivo_solucion, solucion_actual)) {
        return 1;
    }

    auto start_ls = std::chrono::high_resolution_clock::now();
    aplicar_busqueda_local();
    auto end_ls = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duration_ls = end_ls - start_ls;

    std::cout << "\n--- Solucion Final Optimizada ---" << std::endl;
    int clientes_asignados_total = 0;
    for (const auto& cluster : solucion_actual) {
        std::cout << "Cluster " << cluster.id << ": ";
        std::cout << "Carga = " << cluster.carga_actual << "/" << CAPACIDAD_CLUSTER;
        std::cout << " (Clientes: " << cluster.num_clientes << ")" << std::endl; // Usamos num_clientes
        clientes_asignados_total += cluster.num_clientes;
    }
    std::cout << "-----------------------------------" << std::endl;
    std::cout << "Clientes Asignados: " << clientes_asignados_total << "/" << CANTIDAD_CLIENTES << std::endl;
    std::cout << "Costo Final (dist-sq): " << calcular_costo_total(solucion_actual) << std::endl;
    
    auto end_total = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> duration_total = end_total - start;
    
    // Imprimir los resultados
    std::cout << "\n--- Tiempos de Ejecución ---" << std::endl;
    std::cout << "Tiempo de Búsqueda Local (LS): " << duration_ls.count() << " segundos" << std::endl;
    std::cout << "Tiempo total (lectura + LS):   " << duration_total.count() << " segundos" << std::endl;

    return 0;
}