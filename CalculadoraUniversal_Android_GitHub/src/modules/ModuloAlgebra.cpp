#include "calc/modules/ModuloAlgebra.hpp"
#include "calc/math/UtilidadesNumericas.hpp"

#include <Eigen/Dense>
#include <symengine/add.h>
#include <symengine/constants.h>
#include <symengine/derivative.h>
#include <symengine/eval_double.h>
#include <symengine/functions.h>
#include <symengine/integer.h>
#include <symengine/logic.h>
#include <symengine/mul.h>
#include <symengine/ntheory.h>
#include <symengine/pow.h>
#include <symengine/rational.h>
#include <symengine/sets.h>
#include <symengine/simplify.h>
#include <symengine/solve.h>
#include <symengine/subs.h>
#include <symengine/visitor.h>

#include &lt;algorithm&gt;
#include &lt;cmath&gt;
#include &lt;complex&gt;
#include &lt;map&gt;
#include &lt;set&gt;
#include &lt;sstream&gt;

namespace calc {

namespace {

bool extraerCoeficientesPolinomio(const ExprPtr& expr,
                                  const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& var,
                                  std::vector&lt;ExprPtr&gt;& coefs) {
    auto ex = SymEngine::expand(expr);
    if (!SymEngine::has_symbol(*ex, *var)) {
        coefs = {ex};
        return true;
    }

    SymEngine::map_basic_basic cero;
    cero[var] = SymEngine::zero;

    auto verificar = [&](auto& self, const ExprPtr& e) -> int {
        if (!SymEngine::has_symbol(*e, *var)) return 0;
        if (SymEngine::eq(*e, *var)) return 1;
        if (SymEngine::is_a<SymEngine::Add>(*e)) {
            int g = 0;
            for (const auto& a : e->get_args()) {
                int ga = self(self, a);
                if (ga < 0) return -1;
                g = std::max(g, ga);
            }
            return g;
        }
        if (SymEngine::is_a<SymEngine::Mul>(*e)) {
            int g = 0;
            for (const auto& a : e->get_args()) {
                int ga = self(self, a);
                if (ga < 0) return -1;
                g += ga;
            }
            return g;
        }
        if (SymEngine::is_a<SymEngine::Pow>(*e)) {
            auto p = SymEngine::rcp_static_cast<const SymEngine::Pow>(e);
            if (SymEngine::has_symbol(*p->get_exp(), *var)) return -1;
            if (!SymEngine::is_a<SymEngine::Integer>(*p->get_exp())) return -1;
            auto k = SymEngine::rcp_static_cast<const SymEngine::Integer>(p->get_exp())->as_int();
            if (k < 0) return -1;
            int gb = self(self, p->get_base());
            return gb < 0 ? -1 : static_cast<int>(k) * gb;
        }
        return -1;
    };

    int grado = verificar(verificar, ex);
    if (grado < 0 || grado > 40) return false;

    coefs.resize(grado + 1);
    ExprPtr deriv = ex;
    ExprPtr fact = SymEngine::one;
    for (int k = 0; k <= grado; ++k) {
        if (k > 0) {
            deriv = SymEngine::diff(deriv, var);
            fact = SymEngine::mul(fact, SymEngine::integer(k));
        }
        coefs[k] = SymEngine::simplify(SymEngine::div(SymEngine::subs(deriv, cero), fact));
    }
    while (coefs.size() > 1 && SymEngine::eq(*coefs.back(), *SymEngine::zero)) {
        coefs.pop_back();
    }
    return true;
}

ExprPtr separarNumeradorDenominador(const ExprPtr& expr, ExprPtr& num, ExprPtr& den) {
    auto s = SymEngine::simplify(expr);
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Rational(*s)) {
        const auto& r = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Rational&gt;(s)->as_rational_class();
        num = SymEngine::integer(SymEngine::get_num(r));
        den = SymEngine::integer(SymEngine::get_den(r));
        return s;
    }
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Mul(*s)) {
        SymEngine::vec_basic ns, ds;
        for (const auto& a : s->get_args()) {
            if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Pow(*a)) {
                auto p = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Pow&gt;(a);
                if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Integer(*p->get_exp()) &&
                    SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Integer&gt;(p->get_exp())->is_negative()) {
                    ds.push_back(SymEngine::pow(p->get_base(),
                                                SymEngine::mul(SymEngine::integer(-1), p->get_exp())));
                    continue;
                }
            }
            if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Rational(*a)) {
                const auto& r = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Rational&gt;(a)->as_rational_class();
                ns.push_back(SymEngine::integer(SymEngine::get_num(r)));
                ds.push_back(SymEngine::integer(SymEngine::get_den(r)));
                continue;
            }
            ns.push_back(a);
        }
        num = ns.empty() ? SymEngine::one : SymEngine::mul(ns);
        den = ds.empty() ? SymEngine::one : SymEngine::mul(ds);
        return s;
    }
    num = s;
    den = SymEngine::one;
    return s;
}

https://www.google.com/search?q=std::string formatearNumeroLimpio(double v, int digitos = 12) {
    if (std::abs(v) < 1e-11) return "0";
    double redondeado = std::round(v);
    if (std::abs(v - redondeado) < 1e-10) {
        return std::to_string(static_cast&lt;long long&gt;(redondeado));
    }
    std::ostringstream oss;
    oss.precision(digitos);
    oss << v;
    return oss.str();
}

ExprPtr complejoAExpr(std::complex&lt;double&gt; z, int digitos) {
    double re = std::abs(z.real()) < 1e-11 ? 0.0 : z.real();
    double im = std::abs(z.imag()) < 1e-11 ? 0.0 : z.imag();
    auto realExpr = [&](double x) -> ExprPtr {
        double rd = std::round(x);
        if (std::abs(x - rd) < 1e-10) return SymEngine::integer(static_cast&lt;long long&gt;(rd));
        return SymEngine::real_double(x);
    };
    (void)digitos;
    if (im == 0.0) return realExpr(re);
    if (re == 0.0) return SymEngine::mul(realExpr(im), SymEngine::I);
    return SymEngine::add(realExpr(re), SymEngine::mul(realExpr(im), SymEngine::I));
}

ExprPtr reescribirExpr(const ExprPtr& expr, const https://www.google.com/search?q=std::string& destino) {
    using namespace SymEngine;
    if (is_a&lt;Add&gt;(*expr)) {
        vec_basic args;
        for (const auto& a : expr->get_args()) args.push_back(reescribirExpr(a, destino));
        return add(args);
    }
    if (is_a&lt;Mul&gt;(*expr)) {
        vec_basic args;
        for (const auto& a : expr->get_args()) args.push_back(reescribirExpr(a, destino));
        return mul(args);
    }
    if (is_a&lt;Pow&gt;(*expr)) {
        auto p = rcp_static_cast&lt;const Pow&gt;(expr);
        return pow(reescribirExpr(p->get_base(), destino), reescribirExpr(p->get_exp(), destino));
    }
    if (is_a&lt;Sin&gt;(*expr)) {
        auto x = reescribirExpr(expr->get_args()[0], destino);
        if (destino == "exp") return div(sub(exp(mul(I, x)), exp(mul(integer(-1), mul(I, x)))), mul(integer(2), I));
        if (destino == "cos") return cos(sub(div(pi, integer(2)), x));
        if (destino == "tan") return div(mul(integer(2), tan(div(x, integer(2)))), add(one, pow(tan(div(x, integer(2))), integer(2))));
        if (destino == "sinh") return mul(integer(-1), mul(I, sinh(mul(I, x))));
    }
    if (is_a&lt;Cos&gt;(*expr)) {
        auto x = reescribirExpr(expr->get_args()[0], destino);
        if (destino == "exp") return div(add(exp(mul(I, x)), exp(mul(integer(-1), mul(I, x)))), integer(2));
        if (destino == "sin") return sin(add(x, div(pi, integer(2))));
        if (destino == "tan") return div(sub(one, pow(tan(div(x, integer(2))), integer(2))), add(one, pow(tan(div(x, integer(2))), integer(2))));
        if (destino == "cosh") return cosh(mul(I, x));
    }
    if (is_a&lt;Tan&gt;(*expr)) {
        auto x = reescribirExpr(expr->get_args()[0], destino);
        if (destino == "sin" || destino == "cos") return div(sin(x), cos(x));
        if (destino == "exp") return reescribirExpr(div(sin(x), cos(x)), "exp");
        if (destino == "tanh") return mul(integer(-1), mul(I, tanh(mul(I, x))));
    }
    if (is_a&lt;Sinh&gt;(*expr)) {
        auto x = reescribirExpr(expr->get_args()[0], destino);
        if (destino == "exp") return div(sub(exp(x), exp(mul(integer(-1), x))), integer(2));
        if (destino == "sin") return mul(integer(-1), mul(I, sin(mul(I, x))));
    }
    if (is_a&lt;Cosh&gt;(*expr)) {
        auto x = reescribirExpr(expr->get_args()[0], destino);
        if (destino == "exp") return div(add(exp(x), exp(mul(integer(-1), x))), integer(2));
        if (destino == "cos") return cos(mul(I, x));
    }
    if (is_a&lt;Tanh&gt;(*expr)) {
        auto x = reescribirExpr(expr->get_args()[0], destino);
        if (destino == "exp") return div(sub(exp(x), exp(mul(integer(-1), x))), add(exp(x), exp(mul(integer(-1), x))));
        if (destino == "sinh" || destino == "cosh") return div(sinh(x), cosh(x));
    }
    return expr;
}

}  // namespace

std::vector&lt;Operacion&gt; ModuloAlgebra::operaciones() {
    auto P = [](https://www.google.com/search?q=std::string n, https://www.google.com/search?q=std::string e, TipoParametro t = TipoParametro::Expr,
                std::optionalhttps://www.google.com/search?q=std::string d = std::nullopt, https://www.google.com/search?q=std::string a = "") {
        return Parametro{std::move(n), std::move(e), t, std::move(d), std::move(a)};
    };

    return {
        {"evaluar", "Evaluar expresión",
         "Calcula el valor exacto y su aproximación decimal.",
         {P("expr", "Expresión")},
         [this](const MapaValores& v) { return evaluar(std::get<ExprPtr>(v.at("expr"))); },
         "sqrt(2) + 3^2 / 7"},

        {"sustituir", "Evaluar con valores",
         "Sustituye variables por valores y evalúa.",
         {P("expr", "Expresión"),
          P("valores", "Valores", TipoParametro::Sustituciones, std::nullopt, "Formato: x=2, y=pi/3")},
         [this](const MapaValores& v) {
             using MapaSub = std::map<SymEngine::RCP<const SymEngine::Symbol>, ExprPtr, SymEngine::RCPBasicKeyLess>;
             return sustituir(std::get<ExprPtr>(v.at("expr")), std::get<MapaSub>(v.at("valores")));
         },
         "x^2 + y  →  x=3, y=1"},

        {"simplificar", "Simplificar",
         "Simplifica una expresión algebraica.",
         {P("expr", "Expresión")},
         [this](const MapaValores& v) { return simplificar(std::get<ExprPtr>(v.at("expr"))); },
         "(x^2 - 1)/(x - 1)"},

        {"expandir", "Expandir",
         "Desarrolla productos y potencias.",
         {P("expr", "Expresión")},
         [this](const MapaValores& v) { return expandir(std::get<ExprPtr>(v.at("expr"))); },
         "(x + 2y)^4"},

        {"factorizar", "Factorizar",
         "Factoriza polinomios, enteros y racionales.",
         {P("expr", "Expresión"),
          P("gaussiana", "¿Factorizar sobre Q(i)? (s/n)", TipoParametro::Booleano, "n")},
         [this](const MapaValores& v) {
             return factorizar(std::get<ExprPtr>(v.at("expr")), std::get<bool>(v.at("gaussiana")));
         },
         "x^4 - 1   ó   360"},

        {"fracciones_parciales", "Fracciones parciales",
         "Descompone una función racional.",
         {P("expr", "Expresión"), P("variable", "Variable", TipoParametro::Simbolo, "x")},
         [this](const MapaValores& v) {
             return fraccionesParciales(std::get<ExprPtr>(v.at("expr")),
                                        std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("variable")));
         },
         "1/(x^2 - 1)"},

        {"resolver_ecuacion", "Resolver ecuación",
         "Raíces exactas (complejas y reales) de ecuaciones de cualquier grado; respaldo numérico si no hay forma cerrada.",
         {P("ecuacion", "Ecuación", TipoParametro::Ecuacion),
          P("variable", "Incógnita", TipoParametro::Simbolo, "x")},
         [this](const MapaValores& v) {
             return resolverEcuacion(std::get<ExprPtr>(v.at("ecuacion")),
                                     std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("variable")));
         },
         "x^3 - 2x + 1 = 0"},

        {"resolver_sistema", "Resolver sistema de ecuaciones",
         "Sistemas lineales y no lineales (con análisis de rangos en el caso lineal).",
         {P("sistema", "Ecuaciones", TipoParametro::Sistema, std::nullopt, "Sepárelas con ;"),
          P("variables", "Incógnitas", TipoParametro::Simbolos, "", "Separadas por comas; vacío = automático")},
         [this](const MapaValores& v) {
             return resolverSistema(
                 std::get<std::vector<ExprPtr>>(v.at("sistema")),
                 std::get<std::vector<SymEngine::RCP<const SymEngine::Symbol>>>(v.at("variables")));
         },
         "x + y = 3; x*y = 2"},

        {"desigualdad", "Resolver desigualdad",
         "Conjunto solución real de una desigualdad (admite 1<x<5).",
         {P("desigualdad", "Desigualdad", TipoParametro::Ecuacion),
          P("variable", "Variable", TipoParametro::Simbolo, "x")},
         [this](const MapaValores& v) {
             return desigualdad(std::get<ExprPtr>(v.at("desigualdad")),
                                std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("variable")));
         },
         "x^2 - 3x + 2 >= 0"},

        {"simplificar_trig", "Simplificar trigonométrica/hiperbólica",
         "Aplica identidades trigonométricas e hiperbólicas.",
         {P("expr", "Expresión")},
         [this](const MapaValores& v) { return simplificarTrig(std::get<ExprPtr>(v.at("expr"))); },
         "sin(x)^2 + cos(x)^2 + cosh(x)^2 - sinh(x)^2"},

        {"expandir_trig", "Expandir trigonométrica",
         "Expande ángulos suma y múltiples.",
         {P("expr", "Expresión")},
         [this](const MapaValores& v) { return expandirTrig(std::get<ExprPtr>(v.at("expr"))); },
         "sin(2x + y)"},

        {"reescribir", "Reescribir en otra función",
         "Reescribe en términos de sin, cos, tan, exp, sinh, cosh, tanh o log.",
         {P("expr", "Expresión"),
          P("forma", "Reescribir en términos de", TipoParametro::Texto, "exp")},
         [this](const MapaValores& v) {
             return reescribir(std::get<ExprPtr>(v.at("expr")), std::get<std::string>(v.at("forma")));
         },
         "cos(x)  →  exp"},

        {"formas_complejas", "Número complejo: binómica/polar/exp.",
         "Convierte un complejo a sus tres formas y da módulo y argumento.",
         {P("expr", "Número complejo")},
         [this](const MapaValores& v) { return formasComplejas(std::get<ExprPtr>(v.at("expr"))); },
         "(1 + i)^5 / (2 - i)"},

        {"raices_complejas", "Raíces n-ésimas de un complejo",
         "Calcula las n raíces n-ésimas de un número complejo.",
         {P("expr", "Número complejo"), P("n", "Índice n", TipoParametro::Entero, "2")},
         [this](const MapaValores& v) {
             return raicesComplejas(std::get<ExprPtr>(v.at("expr")), std::get<int>(v.at("n")));
         },
         "-8  (n = 3)"}
    };
}

Resultado ModuloAlgebra::evaluar(const ExprPtr& expr) {
    return Resultado{"Evaluación", SymEngine::simplify(expr), {}, {}};
}

Resultado ModuloAlgebra::sustituir(
    const ExprPtr& expr,
    const std::map<SymEngine::RCP&lt;const SymEngine::Symbol&gt;, ExprPtr, SymEngine::RCPBasicKeyLess>& valores) {
    if (valores.empty()) {
        throw ErrorEntrada("Indique al menos una sustitución, p. ej. x=2.");
    }
    SymEngine::map_basic_basic mapa;
    for (const auto& [k, v] : valores) mapa[k] = v;
    return Resultado{"Evaluación con valores", SymEngine::simplify(SymEngine::subs(expr, mapa)), {}, {}};
}

Resultado ModuloAlgebra::simplificar(const ExprPtr& expr) {
    return Resultado{"Simplificación", SymEngine::simplify(expr), {}, {}};
}

Resultado ModuloAlgebra::expandir(const ExprPtr& expr) {
    return Resultado{"Expansión", SymEngine::expand(expr), {}, {}};
}

Resultado ModuloAlgebra::factorizar(const ExprPtr& expr, bool gaussiana) {
    auto s = SymEngine::simplify(expr);
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Integer(*s)) {
        auto n = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Integer&gt;(s)->as_integer_class();
        if (n == 0 || n == 1 || n == -1) return Resultado{"Factorización", s, {}, {}};
        if (n < 0) n = -n;
        auto vecPrimos = SymEngine::prime_factors(SymEngine::integer(n));
        std::map<SymEngine::integer_class, int> conteo;
        for (const auto& p : vecPrimos) conteo[p->as_integer_class()]++;
        std::ostringstream oss;
        bool primero = true;
        if (SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Integer&gt;(s)->is_negative()) oss << "-";
        for (const auto& [p, exp] : conteo) {
            if (!primero) oss << " * ";
            oss << p.get_str();
            if (exp > 1) oss << "^" << exp;
            primero = false;
        }
        return Resultado{"Factorización", oss.str(), {}, {}};
    }

    auto syms = SymEngine::free_symbols(*s);
    if (syms.size() != 1) {
        return Resultado{"Factorización", s, {}, {"Factorización simbólica disponible para enteros y polinomios de una variable."}};
    }
    auto var = SymEngine::rcp_static_cast<const SymEngine::Symbol>(*syms.begin());
    std::vector<ExprPtr> coefs;
    if (!extraerCoeficientesPolinomio(s, var, coefs) || coefs.size() <= 1) {
        return Resultado{"Factorización", s, {}, {}};
    }

    int grado = static_cast<int>(coefs.size()) - 1;
    std::vector<std::complex<double>> coefsNum(grado + 1);
    for (int k = 0; k <= grado; ++k) coefsNum[grado - k] = SymEngine::eval_complex_double(*coefs[k]);
    auto raices = raicesPolinomioEigen(coefsNum);
    std::complex<double> lider = coefsNum[0];

    std::ostringstream oss;
    if (std::abs(lider.real() - 1.0) > 1e-10 || std::abs(lider.imag()) > 1e-10) {
        oss << formatearNumeroLimpio(lider.real()) << "·";
    }

    std::vector<bool> usada(raices.size(), false);
    for (size_t i = 0; i < raices.size(); ++i) {
        if (usada[i]) continue;
        auto r = raices[i];
        if (std::abs(r.imag()) < 1e-9 || gaussiana) {
            usada[i] = true;
            oss << "(" << var->get_name();
            if (std::abs(r.imag()) < 1e-9) {
                if (std::abs(r.real()) > 1e-10) {
                    oss << (r.real() > 0 ? " - " : " + ") << formatearNumeroLimpio(std::abs(r.real()));
                }
            } else {
                oss << " - (" << formatearNumeroLimpio(r.real())
                    << (r.imag() >= 0 ? " + " : " - ") << formatearNumeroLimpio(std::abs(r.imag())) << "i)";
            }
            oss << ")";
        } else {
            usada[i] = true;
            for (size_t j = i + 1; j < raices.size(); ++j) {
                if (!usada[j] && std::abs(raices[j] - std::conj(r)) < 1e-6) {
                    usada[j] = true;
                    break;
                }
            }
            double b = -2.0 * r.real();
            double c = std::norm(r);
            oss << "(" << var->get_name() << "^2";
            if (std::abs(b) > 1e-10) oss << (b >= 0 ? " + " : " - ") << formatearNumeroLimpio(std::abs(b)) << var->get_name();
            if (std::abs(c) > 1e-10) oss << (c >= 0 ? " + " : " - ") << formatearNumeroLimpio(std::abs(c));
            oss << ")";
        }
    }
    return Resultado{"Factorización", oss.str(), {}, {}};
}

Resultado ModuloAlgebra::fraccionesParciales(const ExprPtr& expr,
                                             const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable) {
    ExprPtr num, den;
    separarNumeradorDenominador(expr, num, den);
    std::vector&lt;ExprPtr&gt; cNum, cDen;
    if (!extraerCoeficientesPolinomio(num, variable, cNum) ||
        !extraerCoeficientesPolinomio(den, variable, cDen) || cDen.size() <= 1) {
        return Resultado{"Fracciones parciales", SymEngine::simplify(expr), {}, {}};
    }

    int degD = static_cast<int>(cDen.size()) - 1;
    std::vector<std::complex<double>> coefsD(degD + 1);
    for (int k = 0; k <= degD; ++k) coefsD[degD - k] = SymEngine::eval_complex_double(*cDen[k]);
    auto raices = raicesPolinomioEigen(coefsD);

    struct Polo { double r; int mult; };
    std::vector<Polo> polosReales;
    for (auto z : raices) {
        if (std::abs(z.imag()) > 1e-7) {
            throw ErrorCalculo("Fracciones parciales implementado para denominadores con raíces reales.");
        }
        bool encontrado = false;
        for (auto& p : polosReales) {
            if (std::abs(p.r - z.real()) < 1e-5) {
                p.mult++;
                encontrado = true;
                break;
            }
        }
        if (!encontrado) polosReales.push_back({z.real(), 1});
    }

    int numIncog = degD;
    Eigen::MatrixXd A(numIncog, numIncog);
    Eigen::VectorXd bVec(numIncog);
    double xMuestra = -10.5;
    for (int row = 0; row < numIncog; ++row) {
        while (true) {
            bool cerca = false;
            for (const auto& p : polosReales) {
                if (std::abs(xMuestra - p.r) < 0.25) { cerca = true; break; }
            }
            if (!cerca) break;
            xMuestra += 0.73;
        }
        auto val = evaluarComplejoEn(expr, {{variable, std::complex<double>(xMuestra, 0.0)}});
        bVec(row) = val.real();
        int col = 0;
        for (const auto& p : polosReales) {
            for (int m = 1; m <= p.mult; ++m) {
                A(row, col++) = 1.0 / std::pow(xMuestra - p.r, m);
            }
        }
        xMuestra += 1.13;
    }

    Eigen::VectorXd coefs = A.colPivHouseholderQr().solve(bVec);
    ExprPtr suma = SymEngine::zero;
    int col = 0;
    for (const auto& p : polosReales) {
        for (int m = 1; m <= p.mult; ++m) {
            double c = coefs(col++);
            if (std::abs(c) > 1e-9) {
                auto cExpr = complejoAExpr(c, config_.digitos);
                auto rExpr = complejoAExpr(p.r, config_.digitos);
                auto factor = SymEngine::sub(variable, rExpr);
                suma = SymEngine::add(suma, SymEngine::div(cExpr, SymEngine::pow(factor, SymEngine::integer(m))));
            }
        }
    }
    return Resultado{"Fracciones parciales", suma, {}, {}};
}

Resultado ModuloAlgebra::resolverEcuacion(const ExprPtr& ecuacion,
                                          const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable) {
    auto eq = Analizador::comoEcuacion(ecuacion);
    auto r = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Relational&gt;(eq);
    auto expr = SymEngine::simplify(SymEngine::sub(r->get_arg1(), r->get_arg2()));

    if (!SymEngine::has_symbol(*expr, *variable)) {
        throw ErrorDominio("La ecuación no depende de la variable " + variable->get_name() + ".");
    }

    std::vector<std::pair<std::string, ValorResultado>> extras;
    std::vector<std::string> notas;
    ExprPtr solucion;

    std::vector<ExprPtr> coefs;
    bool esPolinomio = extraerCoeficientesPolinomio(expr, variable, coefs);
    if (esPolinomio) {
        int grado = static_cast<int>(coefs.size()) - 1;
        extras.emplace_back("Grado del polinomio", SymEngine::integer(grado));

        if (grado == 1) {
            solucion = SymEngine::finiteset({SymEngine::simplify(
                SymEngine::div(SymEngine::mul(SymEngine::integer(-1), coefs[0]), coefs[1]))});
        } else if (grado == 2) {
            auto a = coefs[2], b = coefs[1], c = coefs[0];
            auto disc = SymEngine::sub(SymEngine::pow(b, SymEngine::integer(2)),
                                       SymEngine::mul({SymEngine::integer(4), a, c}));
            auto sq = SymEngine::sqrt(disc);
            auto x1 = SymEngine::simplify(SymEngine::div(SymEngine::add(SymEngine::mul(SymEngine::integer(-1), b), sq),
                                                         SymEngine::mul(SymEngine::integer(2), a)));
            auto x2 = SymEngine::simplify(SymEngine::div(SymEngine::sub(SymEngine::mul(SymEngine::integer(-1), b), sq),
                                                         SymEngine::mul(SymEngine::integer(2), a)));
            solucion = SymEngine::finiteset({x1, x2});
        } else {
            try {
                auto s = SymEngine::solve(expr, variable);
                if (SymEngine::is_a<SymEngine::FiniteSet>(*s) &&
                    !SymEngine::rcp_static_cast<const SymEngine::FiniteSet>(s)->get_container().empty()) {
                    solucion = s;
                }
            } catch (...) {
            }
            if (!solucion) {
                std::vector<std::complex<double>> coefsNum(grado + 1);
                for (int k = 0; k <= grado; ++k) {
                    coefsNum[grado - k] = SymEngine::eval_complex_double(*coefs[k]);
                }
                auto raices = raicesPolinomioEigen(coefsNum);
                SymEngine::set_basic cjto;
                for (auto z : raices) cjto.insert(complejoAExpr(z, config_.digitos));
                solucion = SymEngine::finiteset(cjto);
                notas.push_back("Raíces aproximadas numéricamente mediante matriz compañera (Eigen).");
            }
        }
    } else {
        try {
            solucion = SymEngine::solve(expr, variable);
        } catch (...) {
        }
        if (!solucion || SymEngine::is_a<SymEngine::ConditionSet>(*solucion) ||
            SymEngine::is_a<SymEngine::EmptySet>(*solucion)) {
            auto reales = raicesRealesNumericas(expr, variable);
            if (reales.empty()) {
                throw ErrorCalculo("No se encontraron soluciones.",
                                   "Compruebe la ecuación o acote el dominio de búsqueda.");
            }
            SymEngine::set_basic cjto;
            for (double val : reales) cjto.insert(complejoAExpr(val, config_.digitos));
            solucion = SymEngine::finiteset(cjto);
            notas.push_back("Raíces reales aproximadas halladas en [-100, 100]; pueden existir otras fuera de ese intervalo.");
        }
    }

    if (SymEngine::is_a<SymEngine::FiniteSet>(*solucion)) {
        SymEngine::set_basic realesSet;
        for (const auto& elem : SymEngine::rcp_static_cast<const SymEngine::FiniteSet>(solucion)->get_container()) {
            try {
                auto z = SymEngine::eval_complex_double(*elem);
                if (std::abs(z.imag()) < 1e-10) realesSet.insert(elem);
            } catch (...) {
            }
        }
        if (!realesSet.empty()) {
            extras.emplace_back("Soluciones reales", SymEngine::finiteset(realesSet));
        }
    }

    return Resultado{"Solución de la ecuación", solucion, extras, notas};
}

Resultado ModuloAlgebra::resolverSistema(
    const std::vector&lt;ExprPtr&gt;& sistema,
    std::vector<SymEngine::RCP&lt;const SymEngine::Symbol&gt;> variables) {
    std::vector&lt;ExprPtr&gt; exprs;
    for (const auto& e : sistema) {
        auto eq = Analizador::comoEcuacion(e);
        auto r = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Relational&gt;(eq);
        exprs.push_back(SymEngine::simplify(SymEngine::sub(r->get_arg1(), r->get_arg2())));
    }

    if (variables.empty()) {
        std::set<SymEngine::RCP<const SymEngine::Symbol>, SymEngine::RCPBasicKeyLess> syms;
        for (const auto& ex : exprs) {
            for (const auto& s : SymEngine::free_symbols(*ex)) {
                syms.insert(SymEngine::rcp_static_cast<const SymEngine::Symbol>(s));
            }
        }
        variables.assign(syms.begin(), syms.end());
    }
    if (variables.empty()) {
        throw ErrorDominio("El sistema no contiene incógnitas.");
    }

    bool esLineal = true;
    for (const auto& ex : exprs) {
        for (const auto& v : variables) {
            std::vector<ExprPtr> c;
            if (!extraerCoeficientesPolinomio(ex, v, c) || c.size() > 2) {
                esLineal = false;
                break;
            }
        }
        for (size_t i = 0; i < variables.size() && esLineal; ++i) {
            auto d1 = SymEngine::diff(ex, variables[i]);
            for (size_t j = 0; j < variables.size(); ++j) {
                if (!SymEngine::eq(*SymEngine::diff(d1, variables[j]), *SymEngine::zero)) {
                    esLineal = false;
                    break;
                }
            }
        }
        if (!esLineal) break;
    }

    std::vector<std::pair<std::string, ValorResultado>> extras;
    std::vector<std::string> notas;
    std::vector<ExprPtr> varsExpr(variables.begin(), variables.end());
    extras.emplace_back("Incógnitas", varsExpr);

    if (esLineal) {
        const unsigned m = static_cast<unsigned>(exprs.size());
        const unsigned n = static_cast<unsigned>(variables.size());
        SymEngine::DenseMatrix matA(m, n), matB(m, 1);
        Eigen::MatrixXd A(m, n), Ab(m, n + 1);
        Eigen::VectorXd b(m);

        SymEngine::map_basic_basic todoCero;
        for (const auto& v : variables) todoCero[v] = SymEngine::zero;

        for (unsigned i = 0; i < m; ++i) {
            auto c0 = SymEngine::simplify(SymEngine::mul(SymEngine::integer(-1), SymEngine::subs(exprs[i], todoCero)));
            matB.set(i, 0, c0);
            b(i) = SymEngine::eval_double(*c0);
            Ab(i, n) = b(i);
            for (unsigned j = 0; j < n; ++j) {
                auto aij = SymEngine::simplify(SymEngine::diff(exprs[i], variables[j]));
                matA.set(i, j, aij);
                A(i, j) = SymEngine::eval_double(*aij);
                Ab(i, j) = A(i, j);
            }
        }

        Eigen::FullPivLU<Eigen::MatrixXd> luA(A);
        Eigen::FullPivLU<Eigen::MatrixXd> luAb(Ab);
        int rangoA = static_cast<int>(luA.rank());
        int rangoAb = static_cast<int>(luAb.rank());

        extras.emplace_back("Matriz de coeficientes A", matA);
        extras.emplace_back("Vector b", matB);
        extras.emplace_back("rango(A)", SymEngine::integer(rangoA));
        extras.emplace_back("rango([A|b])", SymEngine::integer(rangoAb));

        if (rangoAb > rangoA) {
            notas.push_back("Sistema incompatible (sin solución).");
            return Resultado{"Solución del sistema", SymEngine::emptyset(), extras, notas};
        }

        if (rangoA == static_cast<int>(n)) {
            notas.push_back("Sistema compatible determinado (solución única).");
            auto solVec = SymEngine::linsolve(matA, matB);
            std::vector<ExprPtr> lista;
            for (unsigned j = 0; j < n; ++j) lista.push_back(solVec.get(j, 0));
            return Resultado{"Solución del sistema", lista, extras, notas};
        }

        notas.push_back("Sistema compatible indeterminado: " +
                        std::to_string(n - rangoA) + " parámetro(s) libre(s).");
        Eigen::VectorXd xPart = A.colPivHouseholderQr().solve(b);
        Eigen::MatrixXd ker = luA.kernel();
        std::ostringstream oss;
        for (unsigned j = 0; j < n; ++j) {
            oss << variables[j]->get_name() << " = " << formatearNumeroLimpio(xPart(j));
            for (int k = 0; k < ker.cols(); ++k) {
                double c = ker(j, k);
                if (std::abs(c) > 1e-10) {
                    oss << (c >= 0 ? " + " : " - ") << formatearNumeroLimpio(std::abs(c))
                        << "·t" << (k + 1);
                }
            }
            if (j + 1 < n) oss << "\n";
        }
        return Resultado{"Solución del sistema", oss.str(), extras, notas};
    }

    auto sols = resolverSistemaNumerico(exprs, variables);
    if (sols.empty()) {
        throw ErrorCalculo("No se encontró solución del sistema no lineal.");
    }
    std::vector<std::string> verificadas;
    for (const auto& s : sols) {
        std::vector<std::pair<SymEngine::RCP<const SymEngine::Symbol>, std::complex<double>>> mapa;
        for (size_t j = 0; j < variables.size(); ++j) {
            mapa.emplace_back(variables[j], std::complex<double>(s[j], 0.0));
        }
        bool ok = true;
        for (const auto& ex : exprs) {
            if (std::abs(evaluarComplejoEn(ex, mapa)) > 1e-6) {
                ok = false;
                break;
            }
        }
        if (ok) {
            std::ostringstream oss;
            oss << "(";
            for (size_t j = 0; j < s.size(); ++j) {
                if (j > 0) oss << ", ";
                oss << formatearNumeroLimpio(s[j], config_.digitos);
            }
            oss << ")";
            verificadas.push_back(oss.str());
        }
    }
    if (verificadas.empty()) {
        throw ErrorCalculo("Ninguna candidata superó la verificación por sustitución.");
    }
    std::ostringstream salida;
    salida << "{";
    for (size_t i = 0; i < verificadas.size(); ++i) {
        if (i > 0) salida << ", ";
        salida << verificadas[i];
    }
    salida << "}";
    notas.push_back("Soluciones reales verificadas por sustitución (multiarranque numérico); pueden existir otras.");
    return Resultado{"Solución del sistema", salida.str(), extras, notas};
}

Resultado ModuloAlgebra::desigualdad(const ExprPtr& desig,
                                     const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable) {
    std::vector&lt;ExprPtr&gt; partes;
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::And(*desig)) {
        for (const auto& a : desig->get_args()) partes.push_back(a);
    } else {
        partes.push_back(desig);
    }

    auto cumple = [&](double x) -> bool {
        for (const auto& p : partes) {
            if (!SymEngine::is_a<SymEngine::Relational>(*p) ||
                SymEngine::is_a<SymEngine::Equality>(*p)) {
                throw ErrorDominio("Se esperaba una desigualdad (<, >, <=, >=, !=).");
            }
            auto rel = SymEngine::rcp_static_cast<const SymEngine::Relational>(p);
            auto dif = SymEngine::sub(rel->get_arg1(), rel->get_arg2());
            auto z = evaluarComplejoEn(dif, {{variable, std::complex<double>(x, 0.0)}});
            if (std::abs(z.imag()) > 1e-8) return false;
            double v = z.real();
            if (SymEngine::is_a<SymEngine::LessThan>(*p)) { if (!(v <= 1e-12)) return false; }
            else if (SymEngine::is_a<SymEngine::StrictLessThan>(*p)) { if (!(v < -1e-12)) return false; }
            else if (SymEngine::is_a<SymEngine::Unequality>(*p)) { if (!(std::abs(v) > 1e-10)) return false; }
        }
        return true;
    };

    std::vector<double> criticos;
    for (const auto& p : partes) {
        if (!SymEngine::is_a<SymEngine::Relational>(*p) ||
            SymEngine::is_a<SymEngine::Equality>(*p)) {
            throw ErrorDominio("Se esperaba una desigualdad (<, >, <=, >=, !=).");
        }
        auto rel = SymEngine::rcp_static_cast<const SymEngine::Relational>(p);
        auto dif = SymEngine::sub(rel->get_arg1(), rel->get_arg2());
        auto rs = raicesRealesNumericas(dif, variable);
        criticos.insert(criticos.end(), rs.begin(), rs.end());
    }
    std::sort(criticos.begin(), criticos.end());
    criticos.erase(std::unique(criticos.begin(), criticos.end(),
                               [](double a, double b) { return std::abs(a - b) < 1e-7; }),
                   criticos.end());

    std::vector<double> cortes = {-1e6};
    cortes.insert(cortes.end(), criticos.begin(), criticos.end());
    cortes.push_back(1e6);

    std::vector<ExprPtr> intervalos;
    for (size_t i = 0; i + 1 < cortes.size(); ++i) {
        double mid = 0.5 * (cortes[i] + cortes[i + 1]);
        if (i == 0) mid = cortes[1] - 10.0;
        if (i + 2 == cortes.size()) mid = cortes[i] + 10.0;

        if (cumple(mid)) {
            bool izqInf = (i == 0);
            bool derInf = (i + 2 == cortes.size());
            ExprPtr a = izqInf ? ExprPtr(SymEngine::NegInf) : complejoAExpr(cortes[i], config_.digitos);
            ExprPtr b = derInf ? ExprPtr(SymEngine::Inf) : complejoAExpr(cortes[i + 1], config_.digitos);
            bool abiertoIzq = izqInf || !cumple(cortes[i]);
            bool abiertoDer = derInf || !cumple(cortes[i + 1]);
            intervalos.push_back(SymEngine::interval(a, b, abiertoIzq, abiertoDer));
        }
    }

    if (intervalos.empty()) {
        return Resultado{"Solución de la desigualdad", SymEngine::emptyset(), {}, {}};
    }
    ExprPtr unionRes = intervalos[0];
    for (size_t i = 1; i < intervalos.size(); ++i) {
        unionRes = SymEngine::set_union(unionRes, intervalos[i]);
    }
    return Resultado{"Solución de la desigualdad", unionRes, {}, {}};
}

Resultado ModuloAlgebra::simplificarTrig(const ExprPtr& expr) {
    auto reescExp = SymEngine::simplify(reescribirExpr(expr, "exp"));
    auto gen = SymEngine::simplify(expr);
    std::vector<std::pair<https://www.google.com/search?q=std::string, ValorResultado>> extras = {
        {"Reescrita con exponenciales", reescExp},
        {"Simplificación general", gen}
    };
    return Resultado{"Simplificación trigonométrica", reescExp, extras, {}};
}

Resultado ModuloAlgebra::expandirTrig(const ExprPtr& expr) {
    auto expForm = SymEngine::expand(reescribirExpr(expr, "exp"));
    return Resultado{"Expansión trigonométrica", SymEngine::simplify(expForm), {}, {}};
}

Resultado ModuloAlgebra::reescribir(const ExprPtr& expr, const https://www.google.com/search?q=std::string& forma) {
    https://www.google.com/search?q=std::string f = forma;
    std::transform(f.begin(), f.end(), f.begin(),
                   [](unsigned char c) { return static_cast&lt;char&gt;(std::tolower(c)); });
    static const std::map<https://www.google.com/search?q=std::string, https://www.google.com/search?q=std::string> alias = {
        {"sin", "sin"}, {"sen", "sin"}, {"cos", "cos"}, {"tan", "tan"}, {"tg", "tan"},
        {"exp", "exp"}, {"sinh", "sinh"}, {"senh", "sinh"}, {"cosh", "cosh"},
        {"tanh", "tanh"}, {"tgh", "tanh"}, {"log", "log"}
    };
    auto it = alias.find(f);
    if (it == alias.end()) {
        throw ErrorEntrada("Forma «" + forma + "» no soportada.",
                           "Opciones: sin, cos, tan, exp, sinh, cosh, tanh, log.");
    }
    return Resultado{"Reescritura en " + f, reescribirExpr(expr, it->second), {}, {}};
}

Resultado ModuloAlgebra::formasComplejas(const ExprPtr& expr) {
    auto z = SymEngine::simplify(expr);
    if (!SymEngine::free_symbols(*z).empty()) {
        throw ErrorDominio("Se requiere un número complejo sin variables libres.");
    }
    auto cd = SymEngine::eval_complex_double(*z);
    if (std::abs(cd) < 1e-14) {
        return Resultado{"Número complejo", SymEngine::zero, {},
                         {"El argumento del cero no está definido."}};
    }

    auto parteReal = complejoAExpr(cd.real(), config_.digitos);
    auto parteImag = complejoAExpr(cd.imag(), config_.digitos);
    auto modulo = SymEngine::simplify(SymEngine::abs(z));
    double argNum = std::arg(cd);
    auto argExpr = complejoAExpr(argNum, config_.digitos);
    auto binomica = SymEngine::add(parteReal, SymEngine::mul(parteImag, SymEngine::I));

    std::vector<std::pair<std::string, ValorResultado>> extras = {
        {"Parte real", parteReal},
        {"Parte imaginaria", parteImag},
        {"Módulo", modulo},
        {"Argumento principal (rad)", argExpr},
        {"Argumento (grados)", complejoAExpr(argNum * 180.0 / 3.14159265358979323846, config_.digitos)},
        {"Forma polar", SymEngine::mul(modulo, SymEngine::add(SymEngine::cos(argExpr),
                                                              SymEngine::mul(SymEngine::I, SymEngine::sin(argExpr))))},
        {"Forma exponencial", SymEngine::mul(modulo, SymEngine::exp(SymEngine::mul(SymEngine::I, argExpr)))},
        {"Conjugado", SymEngine::sub(parteReal, SymEngine::mul(parteImag, SymEngine::I))}
    };
    return Resultado{"Forma binómica", binomica, extras, {}};
}

Resultado ModuloAlgebra::raicesComplejas(const ExprPtr& expr, int n) {
    validarEntero(n, "El índice n", 1, 1000);
    auto z = SymEngine::simplify(expr);
    if (!SymEngine::free_symbols(*z).empty()) {
        throw ErrorDominio("Se requiere un número complejo sin variables libres.");
    }
    auto cd = SymEngine::eval_complex_double(*z);
    if (std::abs(cd) < 1e-14) {
        return Resultado{"Raíces n-ésimas", std::vector&lt;ExprPtr&gt;{SymEngine::zero}, {}, {}};
    }
    double r = std::pow(std::abs(cd), 1.0 / n);
    double theta = std::arg(cd);
    constexpr double dosPi = 6.28318530717958647692;
    std::vector&lt;ExprPtr&gt; raices;
    raices.reserve(n);
    for (int k = 0; k < n; ++k) {
        double ang = (theta + dosPi * k) / n;
        std::complex&lt;double&gt; zk(r * std::cos(ang), r * std::sin(ang));
        raices.push_back(complejoAExpr(zk, config_.digitos));
    }
    return Resultado{"Raíces " + std::to_string(n) + "-ésimas", raices,
                     {{"Módulo común", complejoAExpr(r, config_.digitos)}}, {}};
}

}  // namespace calc
