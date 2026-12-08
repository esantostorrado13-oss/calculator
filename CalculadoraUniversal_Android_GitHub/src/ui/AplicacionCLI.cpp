#include "calc/ui/AplicacionCLI.hpp"
#include "calc/core/Formato.hpp"
#include "calc/modules/RegistroModulos.hpp"

#include &lt;algorithm&gt;
#include &lt;cctype&gt;
#include &lt;iomanip&gt;
#include &lt;iostream&gt;

namespace calc {

namespace {

const char* AYUDA_CLI =
    "• Escriba el número de un módulo para abrir su menú.\n"
    "• Escriba directamente una expresión para calcularla (ej.: sqrt(2)+3^2, sen(pi/6)).\n"
    "• La variable «ans» guarda el último resultado: ans*2.\n"
    "• Sintaxis: ^ potencia, sqrt/raiz, sen/cos/tg, ln, log10, e, pi, i, oo, |x|, n!\n"
    "• Ecuaciones con = y desigualdades con <, >, <=, >=, != (admite 1 < x < 5).\n"
    "• Comandos: /menu  /historial  /config  /ayuda  /salir\n"
    "• Durante una operación escriba /c para cancelarla.";

https://www.google.com/search?q=std::string aMinusculas(https://www.google.com/search?q=std::string s) {
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast&lt;char&gt;(std::tolower(c)); });
    return s;
}

bool esEnteroPositivo(const https://www.google.com/search?q=std::string& s) {
    return !s.empty() && std::all_of(s.begin(), s.end(),
                                     [](unsigned char c) { return std::isdigit(c); });
}

}  // namespace

AplicacionCLI::AplicacionCLI() : analizador_(config_) {
    auto [mods, advs] = cargarModulos(config_, analizador_);
    modulos_ = std::move(mods);
    advertencias_ = std::move(advs);
}

void AplicacionCLI::ejecutar() {
    bienvenida();
    mostrarMenuPrincipal();
    while (true) {
        auto entrada = leer("calc");
        if (!entrada.has_value()) break;
        https://www.google.com/search?q=std::string cmd = aMinusculas(*entrada);
        if (cmd == "/salir" || cmd == "/q" || cmd == "salir" || cmd == "exit") break;
        if (entrada->empty()) continue;

        if (cmd == "/menu" || cmd == "/m") {
            mostrarMenuPrincipal();
        } else if (cmd == "/historial" || cmd == "/h") {
            mostrarHistorial();
        } else if (cmd == "/config" || cmd == "/c") {
            menuConfiguracion();
        } else if (cmd == "/ayuda" || cmd == "/?") {
            std::cout << "\n── Ayuda ──────────────────────────────────────────────\n"
                      << AYUDA_CLI
                      << "\n───────────────────────────────────────────────────────\n\n";
        } else if (esEnteroPositivo(*entrada)) {
            int idx = std::stoi(*entrada);
            if (idx >= 1 && idx <= static_cast<int>(modulos_.size())) {
                menuModulo(*modulos_[idx - 1]);
                mostrarMenuPrincipal();
            } else {
                calculoRapido(*entrada);
            }
        } else {
            calculoRapido(*entrada);
        }
    }
    std::cout << "Hasta pronto.\n";
}

std::optionalhttps://www.google.com/search?q=std::string AplicacionCLI::leer(const https://www.google.com/search?q=std::string& etiqueta) {
    std::cout << etiqueta << " › " << std::flush;
    https://www.google.com/search?q=std::string linea;
    if (!std::getline(std::cin, linea)) {
        std::cout << "\n";
        return std::nullopt;
    }
    size_t ini = linea.find_first_not_of(" \t\r\n");
    if (ini == https://www.google.com/search?q=std::string::npos) return "";
    size_t fin = linea.find_last_not_of(" \t\r\n");
    return linea.substr(ini, fin - ini + 1);
}

void AplicacionCLI::bienvenida() {
    std::cout << "╔══════════════════════════════════════════════════════════╗\n"
              << "║            Calculadora Científica Universal              ║\n"
              << "║  Cálculo simbólico (SymEngine) y numérico (Eigen/Boost)  ║\n"
              << "╚══════════════════════════════════════════════════════════╝\n"
              << "Escriba /ayuda para ver la sintaxis.\n\n";
    for (const auto& aviso : advertencias_) {
        std::cout << "⚠ " << aviso << "\n";
    }
}

void AplicacionCLI::mostrarMenuPrincipal() {
    std::cout << "MENÚ PRINCIPAL\n";
    for (size_t i = 0; i < modulos_.size(); ++i) {
        std::cout << "  " << (i + 1) << ") " << modulos_[i]->nombre()
                  << " — " << modulos_[i]->descripcion() << "\n";
    }
    std::cout << "Número = abrir módulo · expresión = calcular · /ayuda · /config · /historial · /salir\n\n";
}

void AplicacionCLI::menuModulo(ModuloBase& modulo) {
    auto ops = modulo.operaciones();
    while (true) {
        std::cout << "\n── " << modulo.nombre() << " ──\n";
        for (size_t i = 0; i < ops.size(); ++i) {
            std::cout << "  " << std::setw(2) << (i + 1) << ") " << ops[i].titulo
                      << " — " << ops[i].descripcion << "\n";
        }
        std::cout << "   0) Volver\n";
        auto entrada = leer(modulo.nombre());
        if (!entrada.has_value()) return;
        https://www.google.com/search?q=std::string cmd = aMinusculas(*entrada);
        if (cmd == "0" || cmd == "v" || cmd == "volver") return;
        if (!esEnteroPositivo(*entrada)) {
            std::cout << "Opción no válida.\n";
            continue;
        }
        int idx = std::stoi(*entrada);
        if (idx < 1 || idx > static_cast&lt;int&gt;(ops.size())) {
            std::cout << "Opción no válida.\n";
            continue;
        }
        ejecutarOperacion(modulo, ops[idx - 1]);
    }
}

void AplicacionCLI::ejecutarOperacion(ModuloBase& modulo, const Operacion& op) {
    std::cout << "\n[ " << op.titulo << " ]\n" << op.descripcion << "\n";
    if (!op.ejemplo.empty()) std::cout << "Ejemplo: " << op.ejemplo << "\n";
    std::cout << "Escriba /c para cancelar.\n";

    MapaValores valores;
    try {
        valores = pedirParametros(op);
    } catch (const OperacionCancelada&) {
        std::cout << "Operación cancelada.\n";
        return;
    }

    try {
        std::cout << "Calculando…\n";
        Resultado res = op.ejecutar(valores);
        mostrarResultado(res);
        registrar(modulo.nombre() + " › " + op.titulo, res);
    } catch (const std::exception& exc) {
        reportarError(exc);
    }
}

MapaValores AplicacionCLI::pedirParametros(const Operacion& op) {
    MapaValores valores;
    for (const auto& p : op.parametros) {
        if (!p.ayuda.empty()) std::cout << "  (" << p.ayuda << ")\n";
        https://www.google.com/search?q=std::string sufijo = p.defecto.has_value() ? (" [Enter=" + *p.defecto + "]") : "";
        while (true) {
            auto txt = leer(p.etiqueta + sufijo);
            if (!txt.has_value()) throw OperacionCancelada();
            https://www.google.com/search?q=std::string low = aMinusculas(*txt);
            if (low == "/c" || low == "/cancelar") throw OperacionCancelada();
            https://www.google.com/search?q=std::string definitivo = (txt->empty() && p.defecto.has_value()) ? *p.defecto : *txt;
            try {
                valores[p.nombre] = analizador_.convertir(p.tipo, definitivo);
                break;
            } catch (const ErrorCalculadora& exc) {
                std::cout << "✖ " << exc.mensaje() << "\n";
                if (!exc.sugerencia().empty()) std::cout << "  " << exc.sugerencia() << "\n";
            }
        }
    }
    return valores;
}

void AplicacionCLI::calculoRapido(const https://www.google.com/search?q=std::string& texto) {
    try {
        Resultado res = evaluarRapido(analizador_, texto);
        mostrarResultado(res);
        registrar(texto, res);
    } catch (const std::exception& exc) {
        reportarError(exc);
    }
}

void AplicacionCLI::mostrarResultado(const Resultado& res) {
    std::cout << "\n" << textoResultado(res, config_) << "\n";
}

void AplicacionCLI::registrar(const https://www.google.com/search?q=std::string& contexto, const Resultado& res) {
    https://www.google.com/search?q=std::string resumen = textoExacto(res.valor, false);
    if (resumen.size() > 90) resumen = resumen.substr(0, 90) + "…";
    historial_.emplace_back(contexto, resumen);
    if (std::holds_alternative&lt;ExprPtr&gt;(res.valor)) {
        const auto& expr = std::get&lt;ExprPtr&gt;(res.valor);
        if (!SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Relational(*expr) &&
            !SymEngine::is_ahttps://www.google.com/search?q=SymEngine::And(*expr)) {
            analizador_.definir("ans", expr);
        }
    }
}

void AplicacionCLI::mostrarHistorial() {
    if (historial_.empty()) {
        std::cout << "El historial está vacío.\n";
        return;
    }
    std::cout << "\n── Historial ──\n";
    size_t inicio = historial_.size() > 30 ? historial_.size() - 30 : 0;
    for (size_t i = inicio; i < historial_.size(); ++i) {
        std::cout << "  " << (i + 1) << ". " << historial_[i].first
                  << "  =>  " << historial_[i].second << "\n";
    }
    std::cout << "\n";
}

void AplicacionCLI::reportarError(const std::exception& exc) {
    auto [msg, sug] = describirError(exc);
    std::cout << "\n✖ Error: " << msg << "\n";
    if (!sug.empty()) std::cout << "  " << sug << "\n";
    std::cout << "\n";
}

void AplicacionCLI::menuConfiguracion() {
    while (true) {
        std::cout << "\n── Configuración ──\n"
                  << "  1) Dígitos de aproximación decimal: " << config_.digitos << "\n"
                  << "  2) Mostrar código LaTeX: " << (config_.mostrarLatex ? "sí" : "no") << "\n"
                  << "  3) Formato 2D con Unicode: " << (config_.formatoBonito ? "sí" : "no") << "\n"
                  << "  4) Interpretar «xy» como x·y: " << (config_.dividirSimbolos ? "sí" : "no") << "\n"
                  << "  5) Modo depuración: " << (config_.depurar ? "sí" : "no") << "\n"
                  << "  0) Volver\n";
        auto op = leer("config");
        if (!op.has_value() || *op == "0" || op->empty()) return;
        if (*op == "1") {
            auto nuevo = leer("Nuevos dígitos (5-1000)");
            if (nuevo.has_value()) {
                try {
                    config_.establecerDigitos(std::stoi(*nuevo));
                } catch (const std::exception& exc) {
                    std::cout << "✖ " << exc.what() << "\n";
                }
            }
        } else if (*op == "2") {
            config_.mostrarLatex = !config_.mostrarLatex;
        } else if (*op == "3") {
            config_.formatoBonito = !config_.formatoBonito;
        } else if (*op == "4") {
            config_.dividirSimbolos = !config_.dividirSimbolos;
        } else if (*op == "5") {
            config_.depurar = !config_.depurar;
        } else {
            std::cout << "Opción no válida.\n";
        }
    }
}

}  // namespace calc
