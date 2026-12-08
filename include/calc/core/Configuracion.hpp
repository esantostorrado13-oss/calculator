#pragma once

#include "calc/core/Excepciones.hpp"
#include &lt;string&gt;

namespace calc {

inline constexpr int DIGITOS_MIN = 5;
inline constexpr int DIGITOS_MAX = 1000;

/**
 * @brief Opciones que el usuario puede modificar durante la sesión.
 */
struct Configuracion {
    int digitos = 15;             ///< Dígitos significativos para la aproximación decimal.
    bool mostrarLatex = false;    ///< Si es true, muestra también el código LaTeX.
    bool formatoBonito = true;    ///< Si es true, renderiza en formato 2D con Unicode.
    bool dividirSimbolos = true;  ///< Si es true, "xy" se interpreta como "x*y".
    bool depurar = false;         ///< Si es true, muestra detalles técnicos adicionales.

    /**
     * @brief Valida y fija el número de dígitos decimales (entre 5 y 1000).
     */
    void establecerDigitos(int valor) {
        if (valor < DIGITOS_MIN || valor > DIGITOS_MAX) {
            throw ErrorEntrada("Los dígitos deben estar entre " +
                               std::to_string(DIGITOS_MIN) + " y " +
                               std::to_string(DIGITOS_MAX) + ".");
        }
        digitos = valor;
    }
};

}  // namespace calc
