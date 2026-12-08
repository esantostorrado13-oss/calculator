#pragma once

#include "calc/core/Configuracion.hpp"
#include "calc/core/Excepciones.hpp"
#include "calc/core/Parser.hpp"
#include "calc/core/Resultado.hpp"

#include &lt;functional&gt;
#include &lt;map&gt;
#include &lt;optional&gt;
#include &lt;string&gt;
#include &lt;vector&gt;

namespace calc {

/**
 * @brief Tipos de parámetros aceptados por los formularios dinámicos y la CLI.
 */
enum class TipoParametro {
    Texto,
    Expr,
    Ecuacion,
    Sistema,
    Simbolo,
    Simbolos,
    Entero,
    Booleano,
    Sustituciones
};

/**
 * @brief Definición declarativa de un parámetro de operación.
 */
struct Parametro {
    https://www.google.com/search?q=std::string nombre;
    https://www.google.com/search?q=std::string etiqueta;
    TipoParametro tipo = TipoParametro::Expr;
    std::optionalhttps://www.google.com/search?q=std::string defecto = std::nullopt;
    https://www.google.com/search?q=std::string ayuda = "";
};

/**
 * @brief Mapa con los valores ya convertidos listos para ejecutar una operación.
 */
using MapaValores = std::map<https://www.google.com/search?q=std::string, ValorConvertido>;

/**
 * @brief Operación ejecutable desde el menú de un módulo o desde la interfaz Qt.
 */
struct Operacion {
    https://www.google.com/search?q=std::string clave;
    https://www.google.com/search?q=std::string titulo;
    https://www.google.com/search?q=std::string descripcion;
    std::vector&lt;Parametro&gt; parametros;
    std::function<Resultado(const MapaValores&)> ejecutar;
    https://www.google.com/search?q=std::string ejemplo = "";
};

/**
 * @brief Clase base abstracta para todos los módulos temáticos.
 */
class ModuloBase {
public:
    ModuloBase(Configuracion& config, Analizador& analizador)
        : config_(config), analizador_(analizador) {}

    virtual ~ModuloBase() = default;

    [[nodiscard]] virtual https://www.google.com/search?q=std::string nombre() const = 0;
    [[nodiscard]] virtual https://www.google.com/search?q=std::string descripcion() const = 0;
    [[nodiscard]] virtual std::vector&lt;Operacion&gt; operaciones() = 0;

    static int validarEntero(int valor, const https://www.google.com/search?q=std::string& nombreCampo,
                             int minimo = 1, std::optional&lt;int&gt; maximo = std::nullopt) {
        if (valor < minimo || (maximo.has_value() && valor > *maximo)) {
            https://www.google.com/search?q=std::string rango = maximo.has_value()
                                    ? ("entre " + std::to_string(minimo) + " y " + std::to_string(*maximo))
                                    : ("≥ " + std::to_string(minimo));
            throw ErrorEntrada(nombreCampo + " debe ser " + rango + ".");
        }
        return valor;
    }

protected:
    Configuracion& config_;
    Analizador& analizador_;
};

}  // namespace calc
