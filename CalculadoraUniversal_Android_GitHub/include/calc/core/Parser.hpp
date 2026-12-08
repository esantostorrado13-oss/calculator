#pragma once

#include "calc/core/Configuracion.hpp"
#include "calc/core/Excepciones.hpp"
#include "calc/core/Resultado.hpp"

#include <symengine/symbol.h>
#include &lt;map&gt;
#include &lt;string&gt;
#include &lt;variant&gt;
#include &lt;vector&gt;

namespace calc {

enum class TipoParametro;

using ValorConvertido = std::variant<
    https://www.google.com/search?q=std::string,
    ExprPtr,
    std::vector&lt;ExprPtr&gt;,
    SymEngine::RCP&lt;const SymEngine::Symbol&gt;,
    std::vector<SymEngine::RCP&lt;const SymEngine::Symbol&gt;>,
    int,
    bool,
    std::map<SymEngine::RCP&lt;const SymEngine::Symbol&gt;, ExprPtr, SymEngine::RCPBasicKeyLess>
>;

class Analizador {
public:
    explicit Analizador(const Configuracion& config);

    void definir(const std::string& nombre, const ExprPtr& valor);
    static std::string normalizar(const std::string& texto);
    ExprPtr analizar(const std::string& texto) const;
    ExprPtr expresion(const std::string& texto) const;
    SymEngine::RCP<const SymEngine::Symbol> simbolo(const std::string& texto) const;
    static std::vector<std::string> dividirNivelSuperior(const std::string& texto,
                                                         const std::string& separadores);
    static ExprPtr comoEcuacion(const ExprPtr& objeto);
    ValorConvertido convertir(TipoParametro tipo, const std::string& texto) const;

private:
    const Configuracion& config_;
    std::map<https://www.google.com/search?q=std::string, ExprPtr> variables_;

    ExprPtr analizarLado(const std::string& texto) const;
};

}  // namespace calc
