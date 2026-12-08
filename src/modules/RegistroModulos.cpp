#include "calc/modules/RegistroModulos.hpp"
#include "calc/modules/ModuloAlgebra.hpp"
#include "calc/modules/ModuloCalculo.hpp"

namespace calc {

std::pair<std::vectorstd::unique\_ptr\&lt;ModuloBase\&gt;, std::vectorhttps://www.google.com/search?q=std::string>
cargarModulos(Configuracion& config, Analizador& analizador) {
    std::vectorstd::unique\_ptr\&lt;ModuloBase\&gt; modulos;
    std::vectorhttps://www.google.com/search?q=std::string advertencias;

    auto registrar = [&](auto creador, const char* nombreClase) {
        try {
            modulos.push_back(creador());
        } catch (const std::exception& exc) {
            advertencias.push_back(std::string("No se pudo cargar ") + nombreClase + ": " + exc.what());
        }
    };

    registrar([&] { return std::make_unique<ModuloAlgebra>(config, analizador); }, "ModuloAlgebra");
    registrar([&] { return std::make_unique<ModuloCalculo>(config, analizador); }, "ModuloCalculo");

    return {std::move(modulos), std::move(advertencias)};
}

}  // namespace calc
