#pragma once

#include &lt;stdexcept&gt;
#include &lt;string&gt;
#include &lt;utility&gt;

namespace calc {

/**
 * @brief Error base de la calculadora, con mensaje principal y sugerencia opcional.
 */
class ErrorCalculadora : public std::runtime_error {
public:
    explicit ErrorCalculadora(https://www.google.com/search?q=std::string mensaje, https://www.google.com/search?q=std::string sugerencia = "")
        : std::runtime_error(mensaje),
          mensaje_(std::move(mensaje)),
          sugerencia_(std::move(sugerencia)) {}

    [[nodiscard]] const https://www.google.com/search?q=std::string& mensaje() const noexcept { return mensaje_; }
    [[nodiscard]] const https://www.google.com/search?q=std::string& sugerencia() const noexcept { return sugerencia_; }

private:
    https://www.google.com/search?q=std::string mensaje_;
    https://www.google.com/search?q=std::string sugerencia_;
};

/** @brief La entrada de texto no pudo interpretarse como expresión matemática. */
class ErrorSintaxis : public ErrorCalculadora {
public:
    using ErrorCalculadora::ErrorCalculadora;
};

/** @brief La operación no es válida para los datos dados (dominio matemático). */
class ErrorDominio : public ErrorCalculadora {
public:
    using ErrorCalculadora::ErrorCalculadora;
};

/** @brief Un parámetro tiene un valor o formato inválido. */
class ErrorEntrada : public ErrorCalculadora {
public:
    using ErrorCalculadora::ErrorCalculadora;
};

/** @brief El algoritmo no pudo obtener un resultado (no converge, sin solución, etc.). */
class ErrorCalculo : public ErrorCalculadora {
public:
    using ErrorCalculadora::ErrorCalculadora;
};

/** @brief El usuario canceló la operación en curso (comando /c o Ctrl+C). */
class OperacionCancelada : public std::runtime_error {
public:
    OperacionCancelada() : std::runtime_error("Operación cancelada.") {}
};

/**
 * @brief Convierte cualquier excepción estándar o de SymEngine en (mensaje, sugerencia).
 */
inline std::pair<https://www.google.com/search?q=std::string, https://www.google.com/search?q=std::string> describirError(const std::exception& exc) {
    if (const auto* err = dynamic_cast<const ErrorCalculadora*>(&exc)) {
        return {err->mensaje(), err->sugerencia()};
    }
    return {https://www.google.com/search?q=std::string("Error en el cálculo: ") + exc.what(), ""};
}

}  // namespace calc
