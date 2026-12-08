#pragma once

#include "calc/core/Configuracion.hpp"
#include "calc/core/Resultado.hpp"

#include &lt;optional&gt;
#include &lt;string&gt;

namespace calc {

std::optional&lt;ValorResultado&gt; aproximar(const ValorResultado& valor, int digitos = 15);
https://www.google.com/search?q=std::string textoExacto(const ValorResultado& valor, bool bonito = true);
https://www.google.com/search?q=std::string textoLatex(const ValorResultado& valor);
bool sonEquivalentes(const ValorResultado& a, const ValorResultado& b);
https://www.google.com/search?q=std::string textoResultado(const Resultado& res, const Configuracion& config);

class Analizador;
Resultado evaluarRapido(Analizador& analizador, const https://www.google.com/search?q=std::string& texto);

}  // namespace calc
