#include "calc/core/Configuracion.hpp"
#include "calc/core/Excepciones.hpp"
#include "calc/ui/AplicacionCLI.hpp"
#include "calc/ui/VentanaPrincipal.hpp"

#include &lt;QApplication&gt;
#include &lt;QMessageBox&gt;

#include &lt;iostream&gt;
#include &lt;optional&gt;
#include &lt;string&gt;
#include &lt;vector&gt;

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

void configurarConsolaUTF8() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
}

void mostrarAyudaCLI(const char* prog) {
    std::cout << "Uso: " << prog << " [opciones]\n\n"
              << "Opciones:\n"
              << "  -e, --evaluar EXPR   Evalúa una expresión en consola y termina\n"
              << "  -d, --digitos N      Dígitos de la aproximación decimal (5-1000)\n"
              << "      --cli            Usa la interfaz de consola\n"
              << "      --gui            Exige la interfaz gráfica\n"
              << "  -h, --help           Muestra esta ayuda\n";
}

}  // namespace

int main(int argc, char* argv[]) {
    configurarConsolaUTF8();

    std::optional<std::string> evaluarExpr;
    std::optional<int> digitos;
    bool forzarCli = false;
    bool forzarGui = false;

    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--cli") {
            forzarCli = true;
        } else if (arg == "--gui") {
            forzarGui = true;
        } else if (arg == "-h" || arg == "--help") {
            mostrarAyudaCLI(argv[0]);
            return 0;
        } else if (arg == "-e" || arg == "--evaluar") {
            if (i + 1 >= argc) {
                std::cerr << "Error: falta la expresión tras " << arg << ".\n";
                return 1;
            }
            evaluarExpr = argv[++i];
        } else if (arg == "-d" || arg == "--digitos") {
            if (i + 1 >= argc) {
                std::cerr << "Error: falta el número tras " << arg << ".\n";
                return 1;
            }
            try {
                int d = std::stoi(argv[++i]);
                calc::Configuracion().establecerDigitos(d);
                digitos = d;
            } catch (const std::exception& exc) {
                std::cerr << "Error en -d/--digitos: " << exc.what() << "\n";
                return 1;
            }
        } else {
            std::cerr << "Opción desconocida: " << arg << "\n";
            mostrarAyudaCLI(argv[0]);
            return 1;
        }
    }

    bool usarCli = forzarCli || evaluarExpr.has_value();

    if (!usarCli) {
#ifdef _WIN32
        HWND consola = GetConsoleWindow();
        DWORD pids[2];
        if (consola && GetConsoleProcessList(pids, 2) == 1) {
            ShowWindow(consola, SW_HIDE);
        }
#endif
        try {
            QApplication app(argc, argv);
            app.setApplicationName("Calculadora Universal");
            calc::VentanaPrincipal ventana(digitos);
            ventana.show();
            return app.exec();
        } catch (const std::exception& exc) {
            if (forzarGui) {
                std::cerr << "No se pudo iniciar la interfaz gráfica: " << exc.what() << "\n";
                return 1;
            }
            usarCli = true;
        }
    }

    calc::AplicacionCLI cli;
    if (digitos.has_value()) {
        cli.configuracion().establecerDigitos(*digitos);
    }
    if (evaluarExpr.has_value()) {
        cli.calculoRapido(*evaluarExpr);
        return 0;
    }
    cli.ejecutar();
    return 0;
}
