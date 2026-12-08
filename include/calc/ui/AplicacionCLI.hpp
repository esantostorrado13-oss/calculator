#pragma once

#include "calc/core/Configuracion.hpp"
#include "calc/core/ModuloBase.hpp"
#include "calc/core/Parser.hpp"

#include &lt;memory&gt;
#include &lt;optional&gt;
#include &lt;string&gt;
#include &lt;utility&gt;
#include &lt;vector&gt;

namespace calc {

class AplicacionCLI {
public:
    AplicacionCLI();

    Configuracion& configuracion() noexcept { return config_; }
    void ejecutar();
    void calculoRapido(const std::string& texto);

private:
    Configuracion config_;
    Analizador analizador_;
    std::vectorstd::unique\_ptr\&lt;ModuloBase\&gt; modulos_;
    std::vectorhttps://www.google.com/search?q=std::string advertencias_;
    std::vector<std::pair<https://www.google.com/search?q=std::string, https://www.google.com/search?q=std::string>> historial_;

    std::optional<std::string> leer(const std::string& etiqueta);
    void bienvenida();
    void mostrarMenuPrincipal();
    void menuModulo(ModuloBase& modulo);
    void ejecutarOperacion(ModuloBase& modulo, const Operacion& op);
    MapaValores pedirParametros(const Operacion& op);
    void mostrarResultado(const Resultado& res);
    void registrar(const std::string& contexto, const Resultado& res);
    void mostrarHistorial();
    void reportarError(const std::exception& exc);
    void menuConfiguracion();
};

}  // namespace calc
