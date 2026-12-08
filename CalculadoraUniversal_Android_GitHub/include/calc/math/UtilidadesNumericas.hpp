#pragma once

#include "calc/core/Resultado.hpp"

#include <symengine/symbol.h>
#include &lt;complex&gt;
#include &lt;vector&gt;

namespace calc {

std::vector&lt;double&gt; raicesRealesNumericas(const ExprPtr& expr,
                                          const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable,
                                          double a = -100.0, double b = 100.0,
                                          int puntos = 20001);

std::vectorstd::complex\&lt;double\&gt; raicesPolinomioEigen(const std::vectorstd::complex\&lt;double\&gt;& coefsMayorAMenor);

std::vectorstd::vector\&lt;double\&gt; resolverSistemaNumerico(
    const std::vector&lt;ExprPtr&gt;& exprs,
    const std::vector<SymEngine::RCP&lt;const SymEngine::Symbol&gt;>& variables,
    int intentos = 60, double rango = 10.0, unsigned int semilla = 12345);

double integrarNumericamente(const ExprPtr& expr,
                             const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable,
                             const ExprPtr& a, const ExprPtr& b);

std::complex&lt;double&gt; evaluarComplejoEn(
    const ExprPtr& expr,
    const std::vector<std::pair<SymEngine::RCP&lt;const SymEngine::Symbol&gt;, std::complex&lt;double&gt;>>& vals);

}  // namespace calc
