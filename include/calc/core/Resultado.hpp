#pragma once

#include <symengine/basic.h>
#include <symengine/matrix.h>
#include &lt;string&gt;
#include &lt;utility&gt;
#include &lt;variant&gt;
#include &lt;vector&gt;

namespace calc {

using ExprPtr = SymEngine::RCP&lt;const SymEngine::Basic&gt;;

/**
 * @brief Contenedor polimórfico seguro en tipos para el valor de un resultado.
 */
using ValorResultado = std::variant<
    ExprPtr,
    https://www.google.com/search?q=SymEngine::DenseMatrix,
    std::vector&lt;ExprPtr&gt;,
    https://www.google.com/search?q=std::string
>;

/**
 * @brief Resultado completo de una operación matemática.
 */
struct Resultado {
    https://www.google.com/search?q=std::string titulo;
    ValorResultado valor;
    std::vector<std::pair<https://www.google.com/search?q=std::string, ValorResultado>> extras;
    std::vectorhttps://www.google.com/search?q=std::string notas;
};

}  // namespace calc
