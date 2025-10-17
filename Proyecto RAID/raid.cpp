#include <iostream>
#include <string>
#include <sstream>
#include <iomanip>
#include <functional> // 
#include <fstream> //para archivos
#include <unordered_map> //para map
#include <vector> //para stl
#include <cstdlib>
#include<cstdio>
#include <bitset>
#include <algorithm>
#define USERPASSWORD 2025 //para una contrasenia
using namespace std;

// Clase base abstracta para todos los sistemas RAID
class RAIDSystem {
protected:
    unordered_map<string, string> datosReconstruidos;
    vector<ofstream> discos; //vector de discos , para varios discos en el sistema
    int numeroDiscos;
    
    // Métodos protegidos comunes
    string generarClave(const string& dato) {
        hash<string> hasher;
        size_t hashValue = hasher(dato);
        stringstream ss;
        ss << hex << hashValue;
        return ss.str();
    }
    //este metodo permite dividir un dato util para raid0
    virtual void dividirDato(const string& dato, vector<string>& partes) = 0; 
    //este metodo lee el contenido de los archivos y los guarda en un unorderep_map
    virtual string reconstruirDato(const vector<string>& partes) = 0;
    
public:
    //constructor del sistema, gestiona la cantidad de discos 
    RAIDSystem(int numDiscos) : numeroDiscos(numDiscos) {
        discos.resize(numDiscos);
    }
    //destructor de la clase , cierra todos los discos (archivos) abiertos
    virtual ~RAIDSystem() {
        for (auto& disco : discos) { //usa for por rango c++11
            if (disco.is_open()) 
                disco.close();
        }
    }
    // Métodos virtuales puros (deben ser implementados por clases derivadas)
    virtual void almacenarDato(const string& dato) = 0; //metodo para almacenar un dato en los discos 
    virtual void cargarData() = 0; //carga los datos en el mapa ordenado
    virtual void mostrarEstado() = 0;
    
    // Métodos comunes que pueden ser reutilizados
    bool buscarDatoPorClave(const string& claveHex) {
        auto it = datosReconstruidos.find(claveHex);
        if (it != datosReconstruidos.end()) {
            cout << "\n DATO ENCONTRADO:" << endl;
            cout << "  Clave: " << claveHex << endl;
            cout << "  Contenido: '" << it->second << "'" << endl;
            cout << "  Longitud: " << it->second.size() << " caracteres" << endl;
            return true;
        } else {
            cout << "\nCLAVE NO ENCONTRADA: " << claveHex << endl;
            return false;
        }
    }
    bool buscarDato(const string& dato) {
        string clave = generarClave(dato);
        cout << "\n BUSCANDO: '" << dato << "'" << endl;
        return buscarDatoPorClave(clave);
    }
    
    void mostrarTodosLosDatos() {
        if (datosReconstruidos.empty()) {
            cout << "\n NO HAY DATOS ALMACENADOS" << endl;
            return;
        }   
        cout << "\nDATOS ALMACENADOS (" << datosReconstruidos.size() << "):" << endl;
        cout << "==========================================" << endl;
        int contador = 1;
        for (const auto& par : datosReconstruidos) {
            cout << contador++ << ". Clave: " << par.first << endl;
            cout << "   Dato: '" << par.second << "'" << endl;
            cout << "   Longitud: " << par.second.size() << " caracteres" << endl;
            cout << "------------------------------------------" << endl;
        }
    }
    
    virtual void limpiarDiscos() {
        datosReconstruidos.clear();
        cout << "\nDISCOS LIMPIADOS: Todos los datos han sido eliminados" << endl;
    }
    
    int getNumeroDiscos() const { return numeroDiscos; }
};
// Implementación de RAID 0
class RAID0 : public RAIDSystem {
private:
    void dividirDato(const string& dato, vector<string>& partes) override {
        if (dato.empty()) {
            partes.resize(2, "");
            return;
        }
        //simulacion de raid 0 con 2 discos 
        size_t mitad = dato.size() / 2; //divide el dato a la mitad
        partes.push_back(dato.substr(0, mitad)); //
        partes.push_back(dato.substr(mitad));
    }
    
    string reconstruirDato(const vector<string>& partes) override {
        if (partes.size() < 2) return "";
        return partes[0] + partes[1];
    }
    
public:
    RAID0() : RAIDSystem(2) {
        discos[0].open("disco1_raid0.txt", ios::app);
        discos[1].open("disco2_raid0.txt", ios::app);
        
        if (!discos[0] || !discos[1]) 
            cerr << "\nERROR CRITICO: uno de los discos se ha daniado" << endl;
        else 
            cout << "\nSistema RAID 0 inicializado correctamente" << endl;
    }
    void almacenarDato(const string& dato) override {
        if (dato.empty()) {
            cout << "\nNo se puede almacenar un dato vacío" << endl;
            return;
        }   
        vector<string> partes;
        dividirDato(dato, partes);
        string clave = generarClave(dato);
        // Guardar en ambos discos
        discos[0] << partes[0] << " " << clave << endl;
        discos[1] << partes[1] << " " << clave << endl;
        
        cout << "\nALMACENADO EXITOSO RAID 0:" << endl;
        cout << "  Dato: '" << dato << "'" << endl;
        cout << "  Clave: " << clave << endl;
        cout << "  Parte 1: '" << partes[0] << "'" << endl;
        cout << "  Parte 2: '" << partes[1] << "'" << endl;
    }
    
    void cargarData() override {
        datosReconstruidos.clear();
        
        unordered_map<string, vector<string>> partesPorClave;
        // Procesar todos los discos
        for (int i = 0; i < numeroDiscos; i++) {
            string nombreArchivo = "disco" + to_string(i+1) + "_raid0.txt";
            ifstream archivo(nombreArchivo);
            
            if (archivo.is_open()) {
                string linea, parte, clave;
                while (getline(archivo, linea)) {
                    if (!linea.empty()) {
                        size_t espacio = linea.find_last_of(' ');
                        if (espacio != string::npos) {
                            parte = linea.substr(0, espacio);
                            clave = linea.substr(espacio + 1);
                            
                            if (partesPorClave.find(clave) == partesPorClave.end()) 
                                partesPorClave[clave] = vector<string>(numeroDiscos, "");
                            partesPorClave[clave][i] = parte;
                        }
                    }
                }
                archivo.close();
            }
        }
        // Reconstruir datos
        for (const auto& par : partesPorClave) 
            datosReconstruidos[par.first] = reconstruirDato(par.second);
    }
    void mostrarEstado() override {
        cout << "\n ESTADO DEL SISTEMA RAID 0:" << endl;
        cout << "==========================================" << endl;
        cout << "• Discos: " << numeroDiscos << endl;
        cout << "• Datos reconstruidos: " << datosReconstruidos.size() << endl;
        for (int i = 0; i < numeroDiscos; i++) {
            string nombreArchivo = "disco" + to_string(i+1) + "_raid0.txt";
            cout << "• Disco " << i+1 << ": " << (ifstream(nombreArchivo) ? "Existente" : "No existente") << endl;
        }
        cout << "==========================================" << endl;
    }
    void limpiarDiscos() override {
        RAIDSystem::limpiarDiscos();
        for (int i = 0; i < numeroDiscos; i++) {
            string nombreArchivo = "disco" + to_string(i+1) + "_raid0.txt";
            ofstream disco(nombreArchivo, ios::trunc);
            disco.close();
        }
    }
};

// Implementación de RAID 1 (Espejo)
class RAID1 : public RAIDSystem {
private:
    vector<bool> discosActivos; // Seguimiento de discos disponibles

    void dividirDato(const string& dato, vector<string>& partes) override {
        partes.resize(numeroDiscos, dato);
    }
    
    string reconstruirDato(const vector<string>& partes) override {
        for (const auto& parte : partes) 
            if (!parte.empty()) return parte;
        return "";
    }
    
    // Nuevo método para verificar estado de discos
    void verificarDiscos() {
        for (int i = 0; i < numeroDiscos; i++) {
            string nombreArchivo = "disco" + to_string(i+1) + "_raid1.txt";
            ifstream testFile(nombreArchivo);
            discosActivos[i] = testFile.is_open();
            testFile.close();
        }
    }
    
public:
    RAID1() : RAIDSystem(2) {
        discosActivos.resize(numeroDiscos, false);
        
        for (int i = 0; i < numeroDiscos; i++) {
            string nombreArchivo = "disco" + to_string(i+1) + "_raid1.txt";
            discos[i].open(nombreArchivo, ios::app);
            discosActivos[i] = discos[i].is_open();
            
            if (!discosActivos[i]) {
                cerr << "\nAdvertencia: Disco " << i+1 << " no disponible" << endl;
            }
        }
        
        // Verificar que al menos un disco esté activo
        bool algunDiscoActivo = false;
        for (bool activo : discosActivos) {
            if (activo) {
                algunDiscoActivo = true;
                break;
            }
        }
        
        if (!algunDiscoActivo) {
            cerr << "\nERROR CRÍTICO: Ningún disco disponible" << endl;
        } else {
            cout << "\nSistema RAID 1 inicializado correctamente" << endl;
            cout << "Discos activos: ";
            for (int i = 0; i < numeroDiscos; i++)
                if (discosActivos[i]) cout << (i+1) << " ";
            cout << endl;
        }
    }
    
    void almacenarDato(const string& dato) override {
        if (dato.empty()) {
            cout << "\nNo se puede almacenar un dato vacío" << endl;
            return;
        }
        
        verificarDiscos(); // Verificar estado actual de discos
        
        vector<string> partes;
        dividirDato(dato, partes);
        string clave = generarClave(dato);
        
        int discosEscritos = 0;
        // Guardar en todos los discos activos
        for (int i = 0; i < numeroDiscos; i++) {
            if (discosActivos[i]) {
                discos[i] << partes[i] << " " << clave << endl;
                discosEscritos++;
            }
        }
        
        cout << "\nALMACENADO EXITOSO RAID 1:" << endl;
        cout << "  Dato: '" << dato << "'" << endl;
        cout << "  Clave: " << clave << endl;
        cout << "  Copias almacenadas: " << discosEscritos << " de " << numeroDiscos << endl;
        
        if (discosEscritos < numeroDiscos) {
            cout << "  ADVERTENCIA: No todos los discos están disponibles" << endl;
        }
    }
    
    void cargarData() override {
        datosReconstruidos.clear();
        verificarDiscos(); // Verificar estado actual de discos
        
        // Intentar leer de cualquier disco activo
        for (int i = 0; i < numeroDiscos; i++) {
            if (discosActivos[i]) {
                string nombreArchivo = "disco" + to_string(i+1) + "_raid1.txt";
                ifstream archivo(nombreArchivo);
                
                if (archivo.is_open()) {
                    string linea, dato, clave;
                    while (getline(archivo, linea)) {
                        if (!linea.empty()) {
                            size_t espacio = linea.find_last_of(' ');
                            if (espacio != string::npos) {
                                dato = linea.substr(0, espacio);
                                clave = linea.substr(espacio + 1);
                                datosReconstruidos[clave] = dato;
                            }
                        }
                    }
                    archivo.close();
                    cout << "Datos cargados desde disco " << (i+1) << endl;
                    break; // Salir después de leer de un disco válido
                }
            }
        }
    }
    
    void mostrarEstado() override {
        verificarDiscos(); // Verificar estado actual de discos
        
        cout << "\n ESTADO DEL SISTEMA RAID 1:" << endl;
        cout << "==========================================" << endl;
        cout << "• Discos en espejo: " << numeroDiscos << endl;
        cout << "• Discos activos: ";
        for (int i = 0; i < numeroDiscos; i++) {
            cout << (discosActivos[i] ? "✓" : "✗") << " ";
        }
        cout << endl;
        cout << "• Datos reconstruidos: " << datosReconstruidos.size() << endl;
        cout << "• Redundancia: " << numeroDiscos << "x" << endl;
        
        for (int i = 0; i < numeroDiscos; i++) {
            string nombreArchivo = "disco" + to_string(i+1) + "_raid1.txt";
            cout << "• Disco " << i+1 << ": " << (discosActivos[i] ? "ACTIVO" : "INACTIVO") << endl;
        }
        
        // Mostrar advertencia si hay discos inactivos
        int discosInactivos = 0;
        for (bool activo : discosActivos) {
            if (!activo) discosInactivos++;
        }
        
        if (discosInactivos > 0) {
            cout << "¡ADVERTENCIA! " << discosInactivos << " disco(s) inactivo(s)" << endl;
            cout << "El sistema puede perder redundancia" << endl;
        }
        
        cout << "==========================================" << endl;
    }
    
     void limpiarDiscos() override {
        RAIDSystem::limpiarDiscos();
        for (int i = 0; i < numeroDiscos; i++) {
            string nombreArchivo = "disco" + to_string(i+1) + "_raid1.txt";
            ofstream disco(nombreArchivo, ios::trunc);
            disco.close();
        }
    }

};
//implementacion raid5
class RAID5 : public RAIDSystem {
private:
    vector<string> paridad;
    int siguienteDiscoParidad;
    bool estadoError;
    
    string calcularParidad(const vector<string>& partes) {
        if (partes.empty()) return "";
        
        size_t max_length = 0;
        for (const auto& parte : partes) {
            if (parte.length() > max_length) {
                max_length = parte.length();
            }
        }
        
        string resultado(max_length, '\0');
        
        for (size_t i = 0; i < max_length; ++i) {
            char paridad_byte = 0;
            for (const auto& parte : partes) {
                char byte = (i < parte.length()) ? parte[i] : 0;
                paridad_byte ^= byte;
            }
            resultado[i] = paridad_byte;
        }
        
        return resultado;
    }
    
public:
    RAID5() : RAIDSystem(4), siguienteDiscoParidad(0), estadoError(false) {
        cout << "Inicializando RAID 5 con 4 discos por defecto" << endl;
        inicializarDiscos();
    }
    
    RAID5(int numDiscos) : RAIDSystem(numDiscos), siguienteDiscoParidad(0), estadoError(false) {
        if (numDiscos < 3) {
            cout << "Advertencia: RAID 5 requiere al menos 3 discos. Se usará el mínimo (3)." << endl;
            numeroDiscos = 3;
            discos.resize(3);
        }
        cout << "Inicializando RAID 5 con " << numeroDiscos << " discos" << endl;
        inicializarDiscos();
    }
    
    void inicializarDiscos() {
        paridad.resize(numeroDiscos);
        
        for (int i = 0; i < numeroDiscos; ++i) {
            string nombreArchivo = "disco" + to_string(i) + ".txt";
            discos[i].open(nombreArchivo, ios::app);
            if (!discos[i].is_open()) {
                cout << "Advertencia: No se pudo abrir el disco: " << nombreArchivo << endl;
                estadoError = true;
            }
        }
    }
    
    void dividirDato(const string& dato, vector<string>& partes) override {
        int partesReales = numeroDiscos - 1;
        
        if (partesReales <= 0) {
            partes.push_back(dato);
            return;
        }
        
        size_t parteSize = dato.length() / partesReales;
        if (dato.length() % partesReales != 0) {
            parteSize++;
        }
        
        partes.clear();
        for (int i = 0; i < partesReales; ++i) {
            size_t inicio = i * parteSize;
            size_t fin = min(inicio + parteSize, dato.length());
            partes.push_back(dato.substr(inicio, fin - inicio));
        }
    }
    
    string reconstruirDato(const vector<string>& partes) override {
        string datoCompleto;
        for (const auto& parte : partes) {
            datoCompleto += parte;
        }
        return datoCompleto;
    }
    
    void almacenarDato(const string& dato) override {
        if (estadoError) {
            cout << "Error: No se puede almacenar dato. El sistema tiene errores." << endl;
            return;
        }
        
        cout << "\n=== ALMACENANDO EN RAID5 ===" << endl;
        cout << "Dato: '" << dato << "'" << endl;
        
        // 1. Dividir el dato
        vector<string> partes;
        dividirDato(dato, partes);
        
        // 2. Calcular paridad
        string paridadCalculada = calcularParidad(partes);
        
        // 3. Determinar disco de paridad
        int discoParidad = siguienteDiscoParidad;
        
        // 4. Almacenar en discos
        for (int i = 0; i < numeroDiscos; ++i) {
            if (!discos[i].is_open()) {
                cout << "Error: Disco " << i << " no está disponible" << endl;
                estadoError = true;
                return;
            }
            
            if (i == discoParidad) {
                // Guardar paridad (convertida a hexadecimal para legibilidad)
                stringstream ss;
                for (unsigned char c : paridadCalculada) {
                    ss << hex << setw(2) << setfill('0') << (int)c;
                }
                discos[i] << "P:" << ss.str() << "\n";
                paridad[i] = paridadCalculada;
            } else {
                // Guardar datos
                int indiceParte = (i < discoParidad) ? i : i - 1;
                string parteDato = (indiceParte < partes.size()) ? partes[indiceParte] : "";
                discos[i] << "D:" << parteDato << "\n";
            }
            
            discos[i].flush();
        }
        
        // 5. Rotar paridad y guardar dato completo para búsquedas
        siguienteDiscoParidad = (siguienteDiscoParidad + 1) % numeroDiscos;
        string clave = generarClave(dato);
        datosReconstruidos[clave] = dato;
        
        cout << "Dato almacenado con clave: " << clave << endl;
    }
    
    void cargarData() override {
        datosReconstruidos.clear();
        cout << "\nCARGANDO DATOS DESDE DISCOS RAID5..." << endl;
        
        // Necesitamos reconstruir los datos completos desde las partes
        unordered_map<int, vector<string>> bloquesPorPosicion;
        
        // Primero, leer todos los bloques de todos los discos
        for (int i = 0; i < numeroDiscos; ++i) {
            ifstream discoEntrada("disco" + to_string(i) + ".txt");
            if (!discoEntrada.is_open()) {
                cout << "Advertencia: No se pudo abrir disco " << i << endl;
                continue;
            }
            
            string linea;
            int bloqueIndex = 0;
            while (getline(discoEntrada, linea)) {
                if (linea.find("D:") == 0) {
                    string dato = linea.substr(2);
                    bloquesPorPosicion[bloqueIndex].push_back(dato);
                }
                bloqueIndex++;
            }
            discoEntrada.close();
        }
        
        // Reconstruir datos completos
        for (const auto& par : bloquesPorPosicion) {
            if (par.second.size() >= numeroDiscos - 1) {
                string datoCompleto;
                for (const auto& parte : par.second) {
                    datoCompleto += parte;
                }
                string clave = generarClave(datoCompleto);
                datosReconstruidos[clave] = datoCompleto;
            }
        }
        
        cout << "Carga completada. Total de datos reconstruidos: " << datosReconstruidos.size() << endl;
    }
    
    void mostrarEstado() override {
        cout << "\n=== ESTADO RAID5 ===" << endl;
        cout << "Discos: " << numeroDiscos << " | ";
        cout << "Siguiente paridad en disco: " << siguienteDiscoParidad << " | ";
        cout << "Datos en memoria: " << datosReconstruidos.size() << endl;
    }
    
    void limpiarDiscos() override {
        RAIDSystem::limpiarDiscos();
        
        for (int i = 0; i < numeroDiscos; ++i) {
            if (discos[i].is_open()) {
                discos[i].close();
            }
            remove(("disco" + to_string(i) + ".txt").c_str());
            discos[i].open("disco" + to_string(i) + ".txt", ios::app);
        }
        
        paridad.clear();
        paridad.resize(numeroDiscos);
        siguienteDiscoParidad = 0;
        estadoError = false;
        
        cout << "Discos RAID5 limpiados" << endl;
    }
};


// Implementación de RAID 10
class RAID10 : public RAIDSystem {
private:
    // Método para dividir los datos en partes para el striping
    void dividirDato(const string& dato, vector<string>& partes) override {
        // Divide el dato en N/2 partes, donde N es el número total de discos
        // El striping se realiza sobre los pares de espejos.
        int numPares = numeroDiscos / 2;
        size_t partSize = dato.length() / numPares;
        for (int i = 0; i < numPares; ++i) {
            partes.push_back(dato.substr(i * partSize, partSize));
        }
    }

    // Método para reconstruir el dato a partir de las partes
    string reconstruirDato(const vector<string>& partes) override {
        string reconstruido = "";
        for (const auto& parte : partes) {
            reconstruido += parte;
        }
        return reconstruido;
    }

public:
    // Constructor
    RAID10(int numDiscos = 4) : RAIDSystem(numDiscos) {
        // RAID 10 requiere un número par de discos, con un mínimo de 4
        if (numDiscos < 4 || numDiscos % 2 != 0) {
            cerr << "\nADVERTENCIA: RAID 10 requiere un mínimo de 4 discos y un número par. Usando 4 por defecto." << endl;
            this->numeroDiscos = 4;
            discos.resize(4);
        }
        for (int i = 0; i < this->numeroDiscos; i++) {
            string nombreArchivo = "disco" + to_string(i + 1) + "_raid10.txt";
            discos[i].open(nombreArchivo, ios::app);
            if (!discos[i].is_open()) {
                cerr << "\nERROR CRITICO: No se pudo abrir el disco " << i + 1 << endl;
            }
        }
        cout << "\nSistema RAID 10 inicializado correctamente con " << this->numeroDiscos << " discos." << endl;
    }

    // Almacena un dato, combinando striping y mirroring
    void almacenarDato(const string& dato) override {
        if (dato.empty()) {
            cout << "\nNo se puede almacenar un dato vacío." << endl;
            return;
        }

        vector<string> partes;
        dividirDato(dato, partes);
        string clave = generarClave(dato);

        // Almacenar cada parte y su espejo
        int numPares = numeroDiscos / 2;
        for (int i = 0; i < numPares; ++i) {
            // Escribe la parte de datos en el primer disco del par
            discos[i * 2] << partes[i] << " " << clave << endl;
            // Escribe la copia en espejo en el segundo disco del par
            discos[i * 2 + 1] << partes[i] << " " << clave << endl;
        }

        cout << "\nALMACENADO EXITOSO RAID 10:" << endl;
        cout << "  Dato: '" << dato << "'" << endl;
        cout << "  Clave: " << clave << endl;
        cout << "  Partes almacenadas y replicadas: " << partes.size() << endl;
    }

    // Carga los datos de los discos
    void cargarData() override {
        datosReconstruidos.clear();
        unordered_map<string, vector<string>> partesPorClave;
        
        for (int i = 0; i < numeroDiscos; i += 2) {
            // Intenta leer de un disco de espejo, si falla, lee del otro
            string nombreArchivo1 = "disco" + to_string(i + 1) + "_raid10.txt";
            string nombreArchivo2 = "disco" + to_string(i + 2) + "_raid10.txt";
            
            ifstream archivo1(nombreArchivo1);
            ifstream archivo2(nombreArchivo2);
            
            ifstream* archivo = nullptr;
            if (archivo1.is_open()) {
                archivo = &archivo1;
            } else if (archivo2.is_open()) {
                cerr << "ADVERTENCIA: Disco " << i + 1 << " no disponible. Leyendo del espejo." << endl;
                archivo = &archivo2;
            } else {
                cerr << "ERROR: Ambos discos del par de espejos " << (i + 1) << " y " << (i + 2) << " no están disponibles." << endl;
                continue; // Saltar a la siguiente iteración
            }
            
            string linea, parte, clave;
            while (getline(*archivo, linea)) {
                if (!linea.empty()) {
                    size_t espacio = linea.find_last_of(' ');
                    if (espacio != string::npos) {
                        parte = linea.substr(0, espacio);
                        clave = linea.substr(espacio + 1);
                        
                        // Si la clave no existe, crea un nuevo vector de partes
                        if (partesPorClave.find(clave) == partesPorClave.end()) {
                            partesPorClave[clave] = vector<string>(numeroDiscos / 2, "");
                        }
                        // Almacena la parte en la posición correcta del vector
                        partesPorClave[clave][i / 2] = parte;
                    }
                }
            }
            
            archivo1.close();
            archivo2.close();
        }

        // Reconstruye los datos combinando las partes
        for (const auto& par : partesPorClave) {
            datosReconstruidos[par.first] = reconstruirDato(par.second);
        }
    }

    // Muestra el estado del sistema RAID 10
    void mostrarEstado() override {
        cout << "\n ESTADO DEL SISTEMA RAID 10:" << endl;
        cout << "==========================================" << endl;
        cout << "• Discos: " << numeroDiscos << endl;
        cout << "• Pares en espejo: " << numeroDiscos / 2 << endl;
        cout << "• Datos reconstruidos: " << datosReconstruidos.size() << endl;
        cout << "==========================================" << endl;
        for (int i = 0; i < numeroDiscos; i += 2) {
            string nombreArchivo1 = "disco" + to_string(i + 1) + "_raid10.txt";
            string nombreArchivo2 = "disco" + to_string(i + 2) + "_raid10.txt";
            bool disco1_ok = ifstream(nombreArchivo1).is_open();
            bool disco2_ok = ifstream(nombreArchivo2).is_open();

            cout << "• Par de espejos " << (i / 2) + 1 << " (Discos " << i + 1 << " y " << i + 2 << "): ";
            if (disco1_ok && disco2_ok) {
                cout << "OK" << endl;
            } else if (disco1_ok || disco2_ok) {
                cout << "Degradado (1 disco fallido)" << endl;
            } else {
                cout << "FALLO (Ambos discos fallidos)" << endl;
            }
        }
        cout << "==========================================" << endl;
    }

    // Limpia los discos
    void limpiarDiscos() override {
        RAIDSystem::limpiarDiscos();
        for (int i = 0; i < numeroDiscos; i++) {
            string nombreArchivo = "disco" + to_string(i + 1) + "_raid10.txt";
            ofstream disco(nombreArchivo, ios::trunc);
            disco.close();
        }
    }
};

// Factory para crear sistemas RAID
RAIDSystem* crearSistemaRAID(int tipo) {
    switch (tipo) {
        case 0: return new RAID0();
        case 1: return new RAID1();
        case 2: return new RAID5();
        case 3: return new RAID10(); 
        default: return nullptr;
    }
}

// Función para mostrar el menú
void mostrarMenu() {
    cout << "\n SISTEMA RAID - MENÚ PRINCIPAL" << endl;
    cout << "==========================================" << endl;
    cout << "1.  Almacenar nuevo dato" << endl;
    cout << "2.  Buscar dato por contenido" << endl;
    cout << "3.  Mostrar todos los datos" << endl;
    cout << "4.  Limpiar todos los discos" << endl;
    cout << "5.  Mostrar estado del sistema" << endl;
    cout << "6.  Cambiar tipo de RAID" << endl;
    cout << "7.  Salir del programa" << endl;
    cout << "==========================================" << endl;
    cout << "Seleccione una opción: ";
}

void mostrarMenuRAID() {
    cout << "\n SELECCIONE TIPO DE RAID:" << endl;
    cout << "==========================================" << endl;
    cout << "0. RAID 0 (Striping)" << endl;
    cout << "1. RAID 1 (Mirroring)" << endl;
    cout << "2. RAID 5 (striping + parity)" << endl;
    cout << "3. RAID 10 (Striping + Mirroring)" << endl;
    cout << "==========================================" << endl;
    cout << "Seleccione una opción: ";
}

int main() {
    int tipoRAID;
    RAIDSystem* sistema;
    
    cout << " INICIALIZANDO SISTEMA RAID" << endl;
    cout << "==========================================" << endl;
    
    //  MOSTRAR MENÚ RAID AL PRINCIPIO
    mostrarMenuRAID();
    cin >> tipoRAID;
    cin.ignore();
    //  Crear sistema con la selección del usuario
    sistema = crearSistemaRAID(tipoRAID);
    if (sistema == nullptr) {
        cout << "Tipo de RAID no válido. Usando RAID 0 por defecto." << endl;
        sistema = new RAID0();  // Valor por defecto
    }
    
    int opcion;
    string entrada;
    
    do {
        mostrarMenu();
        cin >> opcion;
        cin.ignore();
        
        sistema->cargarData();
        
        switch (opcion) {
            case 1:
                cout << "\n INGRESE EL DATO A ALMACENAR: ";
                getline(cin, entrada);
                sistema->almacenarDato(entrada);
                break;
                
            case 2:
                cout << "\n INGRESE EL DATO A BUSCAR: ";
                getline(cin, entrada);
                sistema->buscarDato(entrada);
                break;
                
            case 3:
                sistema->mostrarTodosLosDatos();
                break;
                
            case 4:
                cout << "\n ¿Está seguro de limpiar todos los discos? (s/n): ";
                getline(cin, entrada);
                if (entrada == "s" || entrada == "S") {
                    cout << "\nIngrese la clave del sistema: ";
                    string linea;
                    getline(cin, linea);
                    if (linea == to_string(USERPASSWORD)) {
                        sistema->limpiarDiscos();
                    } else {
                        cout << "\nClave incorrecta intente nuevamente\n";
                    }
                } else {
                    cout << "Operación cancelada" << endl;
                }
                break;
                
            case 5:
                sistema->mostrarEstado();
                break;
                
            case 6:
                mostrarMenuRAID();
                cin >> tipoRAID;
                cin.ignore();
                delete sistema;
                sistema = crearSistemaRAID(tipoRAID);
                if (sistema == nullptr) {
                    cout << "Tipo de RAID no válido. Usando RAID 0 por defecto." << endl;
                    sistema = new RAID0();
                }
                break;
            case 7:
                cout << "\nSistema finalizado" << endl;
                break;
                
            default:
                cout << "\nOpción no válida. Intente nuevamente." << endl;
                break;
        }
        
        if (opcion != 7) {
            cout << "\nPresione Enter para continuar...";
            cin.get();
            system("clear");
        }
        
    } while (opcion != 8);
    
    delete sistema;
    return 0;
}