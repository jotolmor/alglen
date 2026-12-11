// Alglen - pruebas de los ejemplos: cada ejemplos/*.alg debe parsearse sin errores y producir
// exactamente la salida de su .esperado (con las lineas de su .entrada como datos del usuario).
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../motor/es.h"
#include "../motor/interprete.h"
#include "../motor/parser.h"
#include "mini.h"

using namespace alglen;
namespace fs = std::filesystem;

namespace {

// Entrada/salida falsa: sirve las lineas del .entrada y recoge lo que se escribe.
struct ESFalsa : EntradaSalida {
    std::vector<std::string> entrada;
    size_t siguiente = 0;
    std::vector<std::string> salida;
    int lecturasFallidas = 0;

    bool leer(const std::string& /*pregunta*/, std::string& respuesta) override {
        if (siguiente >= entrada.size()) { ++lecturasFallidas; return false; }
        respuesta = entrada[siguiente++];
        return true;
    }
    void escribir(const std::string& texto) override { salida.push_back(texto); }
};

std::string leerArchivo(const fs::path& p) {
    std::ifstream f(p, std::ios::binary);
    std::stringstream ss;
    ss << f.rdbuf();
    return ss.str();
}

// Normaliza CRLF -> LF, quita BOM y devuelve las lineas (ignora el salto final).
std::vector<std::string> lineas(std::string t) {
    if (t.size() >= 3 && (unsigned char)t[0] == 0xEF && (unsigned char)t[1] == 0xBB && (unsigned char)t[2] == 0xBF)
        t.erase(0, 3);
    std::string n;
    for (size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '\r') {
            if (i + 1 < t.size() && t[i + 1] == '\n') continue;
            n += '\n';
        } else {
            n += t[i];
        }
    }
    std::vector<std::string> r;
    std::stringstream ss(n);
    std::string l;
    while (std::getline(ss, l)) r.push_back(l);
    return r;
}

fs::path carpetaEjemplos() {
    for (const char* c : {"ejemplos", "../ejemplos", "../../ejemplos"})
        if (fs::is_directory(c)) return c;
    return {};
}

// Devuelve "" si el ejemplo pasa; si no, el motivo del fallo.
std::string probarEjemplo(const fs::path& alg) {
    std::string fuente = leerArchivo(alg);
    std::vector<Diagnostico> diag;
    Programa prog = parsear(fuente, diag);
    for (const auto& d : diag)
        if (d.esError)
            return "error al analizar, linea " + std::to_string(d.linea) + ": " + d.mensaje +
                   (d.sugerencia.empty() ? "" : " (sugerencia: " + d.sugerencia + ")");

    fs::path esperado = alg;
    esperado.replace_extension(".esperado");
    if (!fs::exists(esperado)) return "falta el archivo " + esperado.filename().string();

    ESFalsa es;
    fs::path entrada = alg;
    entrada.replace_extension(".entrada");
    if (fs::exists(entrada)) es.entrada = lineas(leerArchivo(entrada));

    Interprete interp(prog, es);
    interp.ejecutarTodo();
    if (interp.huboError())
        return "error al ejecutar, linea " + std::to_string(interp.error().linea) + ": " + interp.error().mensaje;
    if (es.siguiente < es.entrada.size())
        return "sobraron " + std::to_string(es.entrada.size() - es.siguiente) + " lineas de entrada sin leer";

    std::vector<std::string> esp = lineas(leerArchivo(esperado));
    if (es.salida == esp) return "";

    std::string msg = "la salida no coincide";
    size_t n = std::max(es.salida.size(), esp.size());
    for (size_t i = 0; i < n; ++i) {
        std::string a = i < es.salida.size() ? es.salida[i] : "<sin linea>";
        std::string b = i < esp.size() ? esp[i] : "<sin linea>";
        if (a != b) {
            msg += " (primera diferencia en la linea " + std::to_string(i + 1) + ": se obtuvo \"" + a +
                   "\" y se esperaba \"" + b + "\")";
            break;
        }
    }
    return msg;
}

}  // namespace

PRUEBA("ejemplos: existen al menos 30 ejemplos con salida esperada") {
    fs::path dir = carpetaEjemplos();
    ESPERAR(!dir.empty());
    if (dir.empty()) return;
    int cuantos = 0;
    for (const auto& e : fs::directory_iterator(dir)) {
        if (e.path().extension() != ".alg") continue;
        ++cuantos;
        fs::path esp = e.path();
        esp.replace_extension(".esperado");
        if (!fs::exists(esp)) {
            std::printf("    falta %s\n", esp.filename().string().c_str());
            ESPERAR(fs::exists(esp));
        }
    }
    ESPERAR(cuantos >= 30);
}

PRUEBA("ejemplos: todos se analizan, se ejecutan y dan la salida esperada") {
    fs::path dir = carpetaEjemplos();
    ESPERAR(!dir.empty());
    if (dir.empty()) return;
    std::vector<fs::path> archivos;
    for (const auto& e : fs::directory_iterator(dir))
        if (e.path().extension() == ".alg") archivos.push_back(e.path());
    std::sort(archivos.begin(), archivos.end());
    for (const auto& alg : archivos) {
        std::string motivo = probarEjemplo(alg);
        if (!motivo.empty()) {
            std::printf("    EJEMPLO %s: %s\n", alg.filename().string().c_str(), motivo.c_str());
            ESPERAR(motivo.empty());
        }
    }
}
