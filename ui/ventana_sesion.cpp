// Alglen UI - sesion de la ventana principal (v0.5): recordar las pestanas, la disposicion y la ventana entre ejecuciones;
// reabrir la ultima pestana cerrada. El formato y los archivos estan en sesion.h/.cpp.
#include <algorithm>
#include <set>

#include "archivos.h"
#include "ventana.h"
#include "tema_win.h"

namespace ui {

namespace {

bool soloEspacios(const std::string& t) {
    for (char c : t)
        if (c != ' ' && c != '\t' && c != '\n' && c != '\r') return false;
    return true;
}

std::wstring rutaAbsoluta(const std::wstring& r) {
    wchar_t buf[MAX_PATH * 4];
    const DWORD cap = (DWORD)(sizeof buf / sizeof buf[0]);
    DWORD n = GetFullPathNameW(r.c_str(), cap, buf, nullptr);
    return (n > 0 && n < cap) ? std::wstring(buf, n) : r;
}

// "sinTitulo_7.alg" -> 7 (0 si no tiene numero)
int numeroDeBorrador(const std::wstring& nombre) {
    size_t a = nombre.find(L'_'), b = nombre.find(L'.');
    if (a == std::wstring::npos || b == std::wstring::npos || b <= a + 1) return 0;
    return _wtoi(nombre.substr(a + 1, b - a - 1).c_str());
}

}  // namespace

// ---------------------------------------------------------------- configuracion

void Ventana::configurarSesion(const OpcionesSesion& o) {
    KillTimer(hwnd_, kTimerSesionId);
    sesionActiva_ = o.activa;
    principal_ = o.principal;
    carpetaSesion_ = o.carpeta.empty() ? carpetaSesionPorDefecto() : o.carpeta;
    msRetardoSesion_ = o.msRetardo;
    msPeriodoSesion_ = o.msPeriodo;
    ultimoGuardadoSesion_.clear();
    if (sesionActiva_) recordar_ = leerRecordar(carpetaSesion_);
    if (sesionActiva_ && principal_ && recordar_ && msPeriodoSesion_ > 0) SetTimer(hwnd_, kTimerSesionId, (UINT)msPeriodoSesion_, nullptr);
    actualizarMenus();
}

void Ventana::ponerRecordar(bool recordar) {
    recordar_ = recordar;
    if (sesionActiva_) {
        escribirRecordar(carpetaSesion_, recordar);
        ultimoGuardadoSesion_.clear();
        if (!recordar) {
            KillTimer(hwnd_, kTimerSesionId);
            borrarSesion(carpetaSesion_);   // no queda nada guardado de la sesion
        } else {
            if (principal_ && msPeriodoSesion_ > 0) SetTimer(hwnd_, kTimerSesionId, (UINT)msPeriodoSesion_, nullptr);
            guardarSesion();
        }
    }
    actualizarMenus();
    ponerEstado(recordar ? L"Se recordarán las pestañas al salir" : L"Ya no se recordarán las pestañas al salir");
}

void Ventana::marcarSesion() {
    if (!sesionActiva_ || !principal_ || !recordar_ || msRetardoSesion_ <= 0) return;
    SetTimer(hwnd_, kTimerSesionId, (UINT)msRetardoSesion_, nullptr);   // reinicia la cuenta atras (agrupa ráfagas de cambios)
}

// Un cambio de texto programa el guardado (borradores) a los msRetardo del PRIMER cambio: no se reinicia con cada tecla,
// asi escribir sin parar tambien se guarda cada ~1,5 s.
void Ventana::marcarSesionTexto() {
    if (!sesionActiva_ || !principal_ || !recordar_ || msRetardoSesion_ <= 0 || sesionTextoPend_) return;
    sesionTextoPend_ = true;
    SetTimer(hwnd_, kTimerSesionId, (UINT)msRetardoSesion_, nullptr);
}

void Ventana::alTemporizadorSesion() {
    sesionTextoPend_ = false;
    guardarSesion();
    KillTimer(hwnd_, kTimerSesionId);
    if (sesionActiva_ && principal_ && recordar_ && msPeriodoSesion_ > 0) SetTimer(hwnd_, kTimerSesionId, (UINT)msPeriodoSesion_, nullptr);
}

void Ventana::ponerDisposicion(double x, double yl, double yr) {
    auto ac = [](double v) { return std::max(0.1, std::min(0.9, v)); };
    splitX_ = ac(x);
    splitYL_ = ac(yl);
    splitYR_ = ac(yr);
    distribuir();
}

// ---------------------------------------------------------------- borradores de pestanas

// Un documento sin ruta con texto sin guardar se recuerda en un borrador ("Sin titulo" con texto, o un archivo que ya no existe
// cuyo texto se recupero).
bool Ventana::esBorradorSesion(const Documento& d) const {
    if (!d.ruta.empty() || !d.editor->modificado()) return false;
    return !d.rutaHuerfana.empty() || !soloEspacios(d.editor->texto());
}

void Ventana::borrarBorradorRuta(const std::wstring& ruta) {
    if (!sesionActiva_ || !principal_ || ruta.empty()) return;
    borrarBorrador(carpetaSesion_, nombreBorradorArchivo(ruta));
}

void Ventana::borrarBorradorDoc(const Documento& d) {
    borrarBorradorRuta(!d.ruta.empty() ? d.ruta : d.rutaHuerfana);
}

// ---------------------------------------------------------------- guardar

bool Ventana::guardarSesion(bool alCerrar) {
    if (!sesionActiva_ || !principal_ || !recordar_ || activo_ < 0) return false;
    EstadoSesion s;
    struct Borrador {
        std::wstring nombre;
        std::string texto;
    };
    std::vector<Borrador> borradores;
    std::set<std::wstring> usados;   // nombres de borrador ya asignados (dos pestanas nunca comparten borrador)
    int activa = -1;
    for (int i = 0; i < (int)docs_.size() && (int)s.pestanas.size() < kMaxPestanasSesion; ++i) {
        Documento& d = *docs_[i];
        EntradaSesion e;
        int l = 1, c = 1;
        d.editor->posicion(l, c);
        e.linea = l;
        e.columna = c;
        e.scroll = d.scrollPend >= 0 ? d.scrollPend : d.editor->primeraLineaVisible();
        // "No guardar" durante el cierre de la ventana: el usuario descarto esos cambios; no se recuperan
        bool descartado = alCerrar && std::find(descartados_.begin(), descartados_.end(), d.id) != descartados_.end();
        if (!d.ruta.empty()) {
            e.ruta = rutaAbsoluta(d.ruta);
            if (d.editor->modificado() && !descartado) {
                // (v0.8) cambios sin guardar de un archivo: borrador aparte (NUNCA se escribe sobre el archivo real)
                std::wstring nombre = nombreBorradorArchivo(e.ruta);
                if (usados.insert(nombre).second) {
                    e.conBorrador = true;
                    e.archivo = nombre;
                    e.base = d.hashBase;
                    borradores.push_back({nombre, d.editor->texto()});
                }
            }
        } else if (!d.rutaHuerfana.empty()) {
            // archivo que ya no existia al restaurar: se sigue recordando con su texto (aunque este vacio)
            if (!d.editor->modificado() || descartado) continue;
            std::wstring nombre = nombreBorradorArchivo(d.rutaHuerfana);
            if (!usados.insert(nombre).second) continue;
            e.ruta = d.rutaHuerfana;
            e.conBorrador = true;
            e.archivo = nombre;
            e.base = 0;
            borradores.push_back({nombre, d.editor->texto()});
        } else {
            // "Sin título": solo si tiene texto sin guardar (una vacia o con el texto de bienvenida no se recuerda)
            std::string t = d.editor->texto();
            if (!d.editor->modificado() || soloEspacios(t) || descartado) continue;
            e.borrador = true;
            e.numero = d.numero;
            e.archivo = nombreBorrador(d.numero);
            borradores.push_back({e.archivo, t});
        }
        if (activa < 0 && i >= activo_) activa = (int)s.pestanas.size();
        s.pestanas.push_back(e);
    }
    if (activa < 0) activa = std::max(0, (int)s.pestanas.size() - 1);
    s.activa = activa;
    WINDOWPLACEMENT wp = {};
    wp.length = sizeof wp;
    if (GetWindowPlacement(hwnd_, &wp)) {
        s.tieneVentana = true;
        s.x = wp.rcNormalPosition.left;
        s.y = wp.rcNormalPosition.top;
        s.ancho = wp.rcNormalPosition.right - wp.rcNormalPosition.left;
        s.alto = wp.rcNormalPosition.bottom - wp.rcNormalPosition.top;
        s.maximizada = wp.showCmd == SW_SHOWMAXIMIZED || (wp.flags & WPF_RESTORETOMAXIMIZED) != 0;
    }
    s.tienePaneles = true;
    s.splitX = (int)(splitX_ * 1000 + 0.5);
    s.splitYL = (int)(splitYL_ * 1000 + 0.5);
    s.splitYR = (int)(splitYR_ * 1000 + 0.5);
    s.tieneTema = true;
    s.oscuro = oscuro_;

    std::string firma = serializarSesion(s);
    for (const auto& b : borradores) firma += std::string("\0", 1) + aUtf8(b.nombre) + std::string("\0", 1) + b.texto;
    if (firma == ultimoGuardadoSesion_) return true;   // nada ha cambiado desde la ultima vez

    bool ok = true;
    std::vector<std::wstring> nombres;
    for (const auto& b : borradores) {
        nombres.push_back(b.nombre);
        ok = escribirBorrador(carpetaSesion_, b.nombre, b.texto) && ok;
    }
    if (!ok) return false;   // sin escribir los borradores no se toca el resto (no se pierde nada ya guardado)
    if (!guardarSesionEnDisco(carpetaSesion_, s)) return false;
    borrarBorradoresExcepto(carpetaSesion_, nombres);   // los borradores que ya no hacen falta
    ultimoGuardadoSesion_ = firma;
    return true;
}

bool Ventana::prepararCierre() {
    bool conSesion = sesionActiva_ && principal_ && recordar_;
    // Con la sesion activa, los "Sin título" con texto no se preguntan: van a un borrador y vuelven al abrir.
    if (!confirmarVarios(-1, conSesion)) return false;
    detener(false);
    if (conSesion && !guardarSesion(true)) {
        // No se pudo escribir la sesion (disco lleno, sin permisos...): se pregunta como siempre para no perder texto.
        bool hayBorradores = false;
        for (const auto& d : docs_) hayBorradores = hayBorradores || esBorradorSesion(*d);
        if (hayBorradores && !confirmarVarios(-1, false)) return false;
    }
    descartados_.clear();
    return true;
}

// ---------------------------------------------------------------- restaurar

int Ventana::crearDocumentoDeSesion(const EntradaSesion& e, const std::wstring& ruta, const std::string& texto, bool primeroLibre,
                                    bool modificada, const std::wstring& rutaHuerfana, int hashBase) {
    int i = primeroLibre ? activo_ : crearDocumento();
    if (i < 0) return -1;
    Documento& d = *docs_[i];
    d.editor->ponerTexto(texto, i == activo_);   // las pestanas ocultas se colorean al activarlas (arranque rapido)
    d.ruta = ruta;
    d.rutaHuerfana = rutaHuerfana;
    d.hashBase = hashBase;
    d.numero = 0;
    if (ruta.empty() && rutaHuerfana.empty()) {
        bool usado = false;
        for (int j = 0; j < (int)docs_.size(); ++j)
            if (j != i && docs_[j]->ruta.empty() && docs_[j]->numero == e.numero) usado = true;
        d.numero = (e.numero > 0 && !usado) ? e.numero : siguienteNumero();
    }
    if (modificada || ruta.empty()) d.editor->marcarModificado();   // el texto solo existe en el borrador: sigue "sin guardar"
    d.editor->ponerCursor(e.linea, e.columna);
    d.scrollPend = e.scroll;
    refrescarPestana(i);
    return i;
}

void Ventana::aplicarScrollPendiente(Documento& d) {
    if (d.scrollPend < 0) return;
    d.editor->ponerPrimeraLinea(d.scrollPend);
    d.scrollPend = -1;
}

void Ventana::refrescarActiva() {
    editor().asegurarColor();
    consola_.limpiar();
    variables_.limpiar();
    KillTimer(hwnd_, kTimerAnalisisId);
    analizar();
    refrescarPestana(activo_);
    actualizarTitulo();
    actualizarPosicion();
    buscador_.refrescar();
}

int Ventana::restaurarSesion() {
    sesionLeida_ = EstadoSesion();
    faltanSesion_ = 0;
    if (!sesionActiva_ || !principal_ || !recordar_ || activo_ < 0) return 0;
    cambiadosSesion_.clear();
    perdidosSesion_.clear();
    EstadoSesion s;
    bool sesionValida = cargarSesion(carpetaSesion_, s);   // si falla (no existe, corrupto, version futura) "s" queda vacio: se sigue igual
    sesionLeida_ = s;
    if (s.tienePaneles) ponerDisposicion(s.splitX / 1000.0, s.splitYL / 1000.0, s.splitYR / 1000.0);
    if (s.tieneTema) aplicarTemaOscuro(s.oscuro);
    else if (g_temaSeguirWindows && windowsPrefiereOscuro()) aplicarTemaOscuro(true);   // primer arranque: tema de Windows (solo lectura del registro)

    bool libre = docs_.size() == 1 && esReutilizable(doc());   // la pestana de bienvenida se aprovecha para la primera
    std::vector<int> mapa(s.pestanas.size(), -1);
    std::set<std::wstring> referenciados;
    int restauradas = 0;
    for (size_t k = 0; k < s.pestanas.size(); ++k) {
        const EntradaSesion& e = s.pestanas[k];
        if (e.borrador) referenciados.insert(e.archivo);
        if ((int)docs_.size() >= kMaxPestanasSesion && !libre) break;
        if (e.conBorrador) referenciados.insert(e.archivo);
        std::string texto;
        std::wstring ruta, huerfana;
        bool modificada = false;
        int base = 0;
        if (e.borrador) {
            if (!leerBorrador(carpetaSesion_, e.archivo, texto) || soloEspacios(texto)) continue;
        } else {
            ruta = rutaAbsoluta(e.ruta);
            int ya = indiceDeRuta(ruta);
            if (ya >= 0) {   // el mismo archivo dos veces en la sesion: una sola pestana
                mapa[k] = ya;
                continue;
            }
            bool existe = existeConTiempo(ruta);
            std::string disco;
            bool leido = existe && leerArchivoTexto(ruta, disco);
            std::string borr;
            if (e.conBorrador && leerBorrador(carpetaSesion_, e.archivo, borr)) {
                // (v0.8) cambios sin guardar de un archivo: se recupera el texto del borrador, marcado como modificado
                texto = borr;
                modificada = true;
                if (leido) {
                    base = huellaTexto(disco);
                    if (e.base != 0 && base != e.base) cambiadosSesion_.push_back(nombreDeArchivo(ruta));   // cambio en disco mientras tanto
                } else {
                    huerfana = ruta;   // el archivo desaparecio: la pestana conserva el nombre, pero sin ruta valida
                    ruta.clear();
                    perdidosSesion_.push_back(nombreDeArchivo(huerfana));
                }
            } else if (leido) {
                texto = disco;
                base = huellaTexto(disco);
            } else {
                ++faltanSesion_;
                continue;
            }
        }
        int i = crearDocumentoDeSesion(e, ruta, texto, libre, modificada, huerfana, base);
        if (i < 0) continue;
        libre = false;
        mapa[k] = i;
        ++restauradas;
    }
    // Rescate: borradores que el archivo de sesion no menciona (sesion.txt corrupto o borrado) tampoco se pierden.
    for (const auto& nombre : listarBorradores(carpetaSesion_)) {
        if (referenciados.count(nombre) || ((int)docs_.size() >= kMaxPestanasSesion && !libre)) continue;
        std::string texto;
        if (!leerBorrador(carpetaSesion_, nombre, texto) || soloEspacios(texto)) continue;
        EntradaSesion e;
        e.borrador = true;
        e.numero = numeroDeBorrador(nombre);
        if (crearDocumentoDeSesion(e, L"", texto, libre) >= 0) {
            libre = false;
            ++restauradas;
        }
    }
    // (v0.8) Borradores de archivos que la sesion no menciona (huerfanos): con la sesion valida son restos de pestanas que ya
    // no existen y se borran; si la sesion estaba corrupta o borrada se rescatan como "Sin titulo" modificadas (no se pierde texto).
    for (const auto& nombre : listarBorradoresArchivo(carpetaSesion_)) {
        if (referenciados.count(nombre)) continue;
        if (sesionValida) {
            borrarBorrador(carpetaSesion_, nombre);
            continue;
        }
        if ((int)docs_.size() >= kMaxPestanasSesion && !libre) continue;
        std::string texto;
        if (!leerBorrador(carpetaSesion_, nombre, texto) || soloEspacios(texto)) continue;
        EntradaSesion e;
        e.borrador = true;
        if (crearDocumentoDeSesion(e, L"", texto, libre) >= 0) {
            libre = false;
            ++restauradas;
        }
    }
    if (restauradas > 0) {
        int destino = -1;
        int n = (int)s.pestanas.size();
        if (n > 0) {
            int a = std::max(0, std::min(s.activa, n - 1));
            for (int k = a; k < n && destino < 0; ++k) destino = mapa[k];
            for (int k = a - 1; k >= 0 && destino < 0; --k) destino = mapa[k];
        }
        if (destino < 0) destino = activo_;
        if (destino == activo_) {
            refrescarActiva();
            SetFocus(editor().edicion());
            aplicarScrollPendiente(doc());
        } else {
            activar(destino);
        }
        ponerEstado(L"Sesión anterior restaurada: " + std::to_wstring(restauradas) + (restauradas == 1 ? L" pestaña" : L" pestañas"));
    }
    avisarFaltantes();
    return restauradas;
}

// Avisos discretos de la restauracion (barra de estado): archivos que faltan, y archivos con texto recuperado que ya no existen
// o que cambiaron en disco. Nunca se pierde texto: en todos esos casos la pestana se abre con el texto recuperado.
void Ventana::avisarFaltantes() {
    std::wstring m;
    auto anadir = [&](const std::wstring& t) { m += (m.empty() ? L"" : L". ") + t; };
    if (faltanSesion_ == 1) anadir(L"No se encontró 1 archivo de la sesión anterior");
    else if (faltanSesion_ > 1) anadir(L"No se encontraron " + std::to_wstring(faltanSesion_) + L" archivos de la sesión anterior");
    if (perdidosSesion_.size() == 1)
        anadir(L"«" + perdidosSesion_[0] + L"» ya no existe en disco: se recuperó tu texto sin guardar (Guardar pedirá un nombre)");
    else if (perdidosSesion_.size() > 1)
        anadir(std::to_wstring(perdidosSesion_.size()) + L" archivos ya no existen en disco: se recuperó tu texto sin guardar (Guardar pedirá un nombre)");
    if (cambiadosSesion_.size() == 1)
        anadir(L"«" + cambiadosSesion_[0] + L"» cambió en disco desde que lo editaste: se recuperó tu texto sin guardar");
    else if (cambiadosSesion_.size() > 1)
        anadir(std::to_wstring(cambiadosSesion_.size()) + L" archivos cambiaron en disco desde que los editaste: se recuperó tu texto sin guardar");
    if (!m.empty()) ponerEstado(m);
}

// ---------------------------------------------------------------- reabrir pestana cerrada

void Ventana::recordarCerrada(Documento& d) {
    if (d.ruta.empty()) return;
    Cerrada c;
    c.ruta = rutaAbsoluta(d.ruta);
    d.editor->posicion(c.linea, c.columna);
    for (size_t i = 0; i < cerradas_.size(); ++i)
        if (_wcsicmp(cerradas_[i].ruta.c_str(), c.ruta.c_str()) == 0) {
            cerradas_.erase(cerradas_.begin() + i);
            break;
        }
    cerradas_.push_back(c);
    if (cerradas_.size() > 10) cerradas_.erase(cerradas_.begin());
    actualizarMenus();
}

bool Ventana::reabrirCerrada() {
    while (!cerradas_.empty()) {
        Cerrada c = cerradas_.back();
        cerradas_.pop_back();
        if (indiceDeRuta(c.ruta) >= 0) continue;   // ya se volvio a abrir por otro camino
        if (!existeConTiempo(c.ruta, 1500)) continue;
        if (abrirEnPestana(c.ruta, true)) {
            editor().ponerCursor(c.linea, c.columna);
            editor().ponerPrimeraLinea(std::max(0, c.linea - 5));
            actualizarPosicion();
            actualizarMenus();
            ponerEstado(L"Reabierta: " + nombreDeArchivo(c.ruta));
            return true;
        }
    }
    actualizarMenus();
    ponerEstado(L"No hay pestañas cerradas que reabrir");
    return false;
}

}  // namespace ui
