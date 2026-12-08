#include "calc/modules/ModuloCalculo.hpp"
#include "calc/math/UtilidadesNumericas.hpp"

#include <symengine/add.h>
#include <symengine/constants.h>
#include <symengine/derivative.h>
#include <symengine/eval_double.h>
#include <symengine/functions.h>
#include <symengine/integer.h>
#include <symengine/mul.h>
#include <symengine/ntheory.h>
#include <symengine/pow.h>
#include <symengine/rational.h>
#include <symengine/series.h>
#include <symengine/simplify.h>
#include <symengine/subs.h>
#include <symengine/visitor.h>

#include &lt;cmath&gt;
#include &lt;optional&gt;
#include &lt;set&gt;
#include &lt;sstream&gt;

namespace calc {

namespace {

bool esLinealEn(const ExprPtr& arg, const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& x,
                ExprPtr& a, ExprPtr& b) {
    auto da = SymEngine::simplify(SymEngine::diff(arg, x));
    if (SymEngine::has_symbol(*da, *x) || SymEngine::eq(*da, *SymEngine::zero)) return false;
    SymEngine::map_basic_basic cero;
    cero[x] = SymEngine::zero;
    a = da;
    b = SymEngine::simplify(SymEngine::subs(arg, cero));
    return true;
}

std::optional&lt;ExprPtr&gt; integrarSimbolico(const ExprPtr& expr,
                                         const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& x,
                                         int profundidad = 0) {
    using namespace SymEngine;
    if (profundidad > 6) return std::nullopt;

    auto e = simplify(expand(expr));
    if (!has_symbol(*e, *x)) return mul(e, x);
    if (eq(*e, *x)) return div(pow(x, integer(2)), integer(2));

    if (is_a<Add>(*e)) {
        vec_basic terminos;
        for (const auto& t : e->get_args()) {
            auto it = integrarSimbolico(t, x, profundidad + 1);
            if (!it.has_value()) return std::nullopt;
            terminos.push_back(*it);
        }
        return simplify(add(terminos));
    }

    if (is_a<Mul>(*e)) {
        vec_basic ctes, vars;
        for (const auto& a : e->get_args()) {
            if (!has_symbol(*a, *x)) ctes.push_back(a);
            else vars.push_back(a);
        }
        if (!ctes.empty() && !vars.empty()) {
            auto sub = integrarSimbolico(mul(vars), x, profundidad + 1);
            if (!sub.has_value()) return std::nullopt;
            return simplify(mul(mul(ctes), *sub));
        }
    }

    if (is_a<Pow>(*e)) {
        auto p = rcp_static_cast<const Pow>(e);
        ExprPtr a, b;
        if (!has_symbol(*p->get_exp(), *x) && esLinealEn(p->get_base(), x, a, b)) {
            if (eq(*p->get_exp(), *integer(-1))) {
                return div(log(abs(p->get_base())), a);
            }
            auto np1 = add(p->get_exp(), one);
            return div(pow(p->get_base(), np1), mul(a, np1));
        }
        if (eq(*p->get_base(), *E) && esLinealEn(p->get_exp(), x, a, b)) {
            return div(e, a);
        }
    }

    ExprPtr a, b;
    if (is_a<Sin>(*e) && esLinealEn(e->get_args()[0], x, a, b)) {
        return div(mul(integer(-1), cos(e->get_args()[0])), a);
    }
    if (is_a<Cos>(*e) && esLinealEn(e->get_args()[0], x, a, b)) {
        return div(sin(e->get_args()[0]), a);
    }
    if (is_a<Tan>(*e) && esLinealEn(e->get_args()[0], x, a, b)) {
        return div(mul(integer(-1), log(abs(cos(e->get_args()[0])))), a);
    }
    if (is_a<Sinh>(*e) && esLinealEn(e->get_args()[0], x, a, b)) {
        return div(cosh(e->get_args()[0]), a);
    }
    if (is_a<Cosh>(*e) && esLinealEn(e->get_args()[0], x, a, b)) {
        return div(sinh(e->get_args()[0]), a);
    }
    if (is_a<Log>(*e) && esLinealEn(e->get_args()[0], x, a, b)) {
        auto u = e->get_args()[0];
        return div(sub(mul(u, log(u)), u), a);
    }

    if (is_a<Mul>(*e) && e->get_args().size() >= 2) {
        vec_basic uPart, dvPart;
        for (const auto& f : e->get_args()) {
            if (eq(*f, *x) || (is_a<Pow>(*f) && eq(*rcp_static_cast<const Pow>(f)->get_base(), *x) &&
                               is_a<Integer>(*rcp_static_cast<const Pow>(f)->get_exp()) &&
                               rcp_static_cast<const Integer>(rcp_static_cast<const Pow>(f)->get_exp())->is_positive())) {
                uPart.push_back(f);
            } else {
                dvPart.push_back(f);
            }
        }
        if (!uPart.empty() && !dvPart.empty()) {
            auto u = mul(uPart);
            auto dv = mul(dvPart);
            auto v = integrarSimbolico(dv, x, profundidad + 1);
            if (v.has_value()) {
                auto du = diff(u, x);
                auto resto = integrarSimbolico(mul(du, *v), x, profundidad + 1);
                if (resto.has_value()) {
                    return simplify(sub(mul(u, *v), *resto));
                }
            }
        }
    }

    return std::nullopt;
}

std::optional&lt;ExprPtr&gt; laplaceSimbolico(const ExprPtr& expr,
                                        const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& t,
                                        const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& s) {
    using namespace SymEngine;
    auto e = simplify(expand(expr));

    if (!has_symbol(*e, *t)) {
        return div(e, s);
    }
    if (is_a<Add>(*e)) {
        vec_basic terminos;
        for (const auto& arg : e->get_args()) {
            auto l = laplaceSimbolico(arg, t, s);
            if (!l.has_value()) return std::nullopt;
            terminos.push_back(*l);
        }
        return simplify(add(terminos));
    }

    if (is_a<Mul>(*e)) {
        vec_basic ctes, otros;
        ExprPtr desplazamiento = zero;
        int potenciaT = 0;

        for (const auto& f : e->get_args()) {
            if (!has_symbol(*f, *t)) {
                ctes.push_back(f);
            } else if (is_a<Pow>(*f) && eq(*rcp_static_cast<const Pow>(f)->get_base(), *E)) {
                ExprPtr a, b;
                if (esLinealEn(rcp_static_cast<const Pow>(f)->get_exp(), t, a, b)) {
                    desplazamiento = add(desplazamiento, a);
                    if (!eq(*b, *zero)) ctes.push_back(exp(b));
                } else {
                    otros.push_back(f);
                }
            } else if (eq(*f, *t)) {
                potenciaT += 1;
            } else if (is_a<Pow>(*f) && eq(*rcp_static_cast<const Pow>(f)->get_base(), *t) &&
                       is_a<Integer>(*rcp_static_cast<const Pow>(f)->get_exp()) &&
                       rcp_static_cast<const Integer>(rcp_static_cast<const Pow>(f)->get_exp())->is_positive()) {
                potenciaT += static_cast<int>(
                    rcp_static_cast<const Integer>(rcp_static_cast<const Pow>(f)->get_exp())->as_int());
            } else {
                otros.push_back(f);
            }
        }

        if (!ctes.empty() || !eq(*desplazamiento, *zero) || potenciaT > 0) {
            ExprPtr base = otros.empty() ? one : mul(otros);
            auto F = laplaceSimbolico(base, t, s);
            if (!F.has_value()) return std::nullopt;
            ExprPtr res = *F;
            for (int k = 0; k < potenciaT; ++k) {
                res = mul(integer(-1), diff(res, s));
            }
            if (!eq(*desplazamiento, *zero)) {
                map_basic_basic m;
                m[s] = sub(s, desplazamiento);
                res = subs(res, m);
            }
            if (!ctes.empty()) res = mul(mul(ctes), res);
            return simplify(res);
        }
    }

    if (eq(*e, *t)) return div(one, pow(s, integer(2)));
    if (is_a<Pow>(*e)) {
        auto p = rcp_static_cast<const Pow>(e);
        if (eq(*p->get_base(), *t) && is_a<Integer>(*p->get_exp())) {
            auto n = rcp_static_cast<const Integer>(p->get_exp())->as_int();
            if (n >= 0) {
                return div(factorial(static_cast<unsigned long>(n)), pow(s, integer(n + 1)));
            }
        }
        ExprPtr a, b;
        if (eq(*p->get_base(), *E) && esLinealEn(p->get_exp(), t, a, b)) {
            return div(exp(b), sub(s, a));
        }
    }

    ExprPtr w, phi;
    if (is_a<Sin>(*e) && esLinealEn(e->get_args()[0], t, w, phi) && eq(*phi, *zero)) {
        return div(w, add(pow(s, integer(2)), pow(w, integer(2))));
    }
    if (is_a<Cos>(*e) && esLinealEn(e->get_args()[0], t, w, phi) && eq(*phi, *zero)) {
        return div(s, add(pow(s, integer(2)), pow(w, integer(2))));
    }
    if (is_a<Sinh>(*e) && esLinealEn(e->get_args()[0], t, w, phi) && eq(*phi, *zero)) {
        return div(w, sub(pow(s, integer(2)), pow(w, integer(2))));
    }
    if (is_a<Cosh>(*e) && esLinealEn(e->get_args()[0], t, w, phi) && eq(*phi, *zero)) {
        return div(s, sub(pow(s, integer(2)), pow(w, integer(2))));
    }

    return std::nullopt;
}

std::optional&lt;ExprPtr&gt; laplaceInversaSimbolica(const ExprPtr& expr,
                                               const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& s,
                                               const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& t) {
    using namespace SymEngine;
    auto e = simplify(expand(expr));
    if (is_a&lt;Add&gt;(*e)) {
        vec_basic terminos;
        for (const auto& a : e->get_args()) {
            auto r = laplaceInversaSimbolica(a, s, t);
            if (!r.has_value()) return std::nullopt;
            terminos.push_back(*r);
        }
        return simplify(add(terminos));
    }

    if (is_a<Mul>(*e)) {
        vec_basic ctes, vars;
        for (const auto& a : e->get_args()) {
            if (!has_symbol(*a, *s)) ctes.push_back(a);
            else vars.push_back(a);
        }
        if (!ctes.empty() && !vars.empty()) {
            auto r = laplaceInversaSimbolica(mul(vars), s, t);
            if (!r.has_value()) return std::nullopt;
            return simplify(mul(mul(ctes), *r));
        }
    }

    if (is_a<Pow>(*e)) {
        auto p = rcp_static_cast<const Pow>(e);
        if (is_a<Integer>(*p->get_exp())) {
            auto n = rcp_static_cast<const Integer>(p->get_exp())->as_int();
            if (n < 0) {
                int m = static_cast<int>(-n);
                ExprPtr a, b;
                if (esLinealEn(p->get_base(), s, a, b) && eq(*a, *one)) {
                    auto shift = mul(integer(-1), b);
                    return div(mul(pow(t, integer(m - 1)), exp(mul(shift, t))),
                               factorial(static_cast<unsigned long>(m - 1)));
                }
                if (m == 1) {
                    auto dif = simplify(sub(p->get_base(), pow(s, integer(2))));
                    if (!has_symbol(*dif, *s)) {
                        auto w = sqrt(dif);
                        return div(sin(mul(w, t)), w);
                    }
                }
            }
        }
    }

    auto sDiv = simplify(div(e, s));
    if (is_a<Pow>(*sDiv)) {
        auto p = rcp_static_cast<const Pow>(sDiv);
        if (eq(*p->get_exp(), *integer(-1))) {
            auto dif = simplify(sub(p->get_base(), pow(s, integer(2))));
            if (!has_symbol(*dif, *s)) {
                return cos(mul(sqrt(dif), t));
            }
        }
    }
    return std::nullopt;
}

}  // namespace

std::vector&lt;Operacion&gt; ModuloCalculo::operaciones() {
    auto P = [](https://www.google.com/search?q=std::string n, https://www.google.com/search?q=std::string e, TipoParametro t = TipoParametro::Expr,
                std::optionalhttps://www.google.com/search?q=std::string d = std::nullopt, https://www.google.com/search?q=std::string a = "") {
        return Parametro{std::move(n), std::move(e), t, std::move(d), std::move(a)};
    };
    Parametro x = P("variable", "Variable", TipoParametro::Simbolo, "x");

    return {
        {"derivada", "Derivada ordinaria",
         "Derivada de cualquier orden respecto a una variable.",
         {P("expr", "Función f"), x, P("orden", "Orden", TipoParametro::Entero, "1")},
         [this](const MapaValores& v) {
             return derivada(std::get<ExprPtr>(v.at("expr")),
                             std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("variable")),
                             std::get<int>(v.at("orden")));
         },
         "sin(x)*e^(2x)"},

        {"derivada_parcial", "Derivadas parciales",
         "Derivadas parciales mixtas; con ≥2 variables añade gradiente y hessiana.",
         {P("expr", "Función f"),
          P("variables", "Variables a derivar en orden", TipoParametro::Simbolos, std::nullopt,
            "Ejemplo: x,y,x  →  ∂³f/∂x²∂y")},
         [this](const MapaValores& v) {
             return derivadaParcial(
                 std::get<ExprPtr>(v.at("expr")),
                 std::get<std::vector<SymEngine::RCP<const SymEngine::Symbol>>>(v.at("variables")));
         },
         "x^3*y^2 + sin(x*y)"},

        {"integral_indefinida", "Integral indefinida",
         "Primitiva simbólica.",
         {P("expr", "Función f"), x},
         [this](const MapaValores& v) {
             return integralIndefinida(std::get<ExprPtr>(v.at("expr")),
                                       std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("variable")));
         },
         "x*e^x*cos(x)"},

        {"integral_definida", "Integral definida / impropia",
         "Integral exacta; si no hay primitiva elemental da la aproximación numérica (use oo para ∞).",
         {P("expr", "Función f"), x,
          P("a", "Límite inferior", TipoParametro::Expr, "0"),
          P("b", "Límite superior", TipoParametro::Expr, "1")},
         [this](const MapaValores& v) {
             return integralDefinida(std::get<ExprPtr>(v.at("expr")),
                                     std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("variable")),
                                     std::get<ExprPtr>(v.at("a")),
                                     std::get<ExprPtr>(v.at("b")));
         },
         "e^(-x^2)  de -oo a oo"},

        {"limite", "Límite",
         "Límite bilateral o lateral, finito o en el infinito.",
         {P("expr", "Función f"), x,
          P("punto", "Punto (use oo para ∞)", TipoParametro::Expr, "0"),
          P("direccion", "Dirección (+, - o +-)", TipoParametro::Texto, "+-")},
         [this](const MapaValores& v) {
             return limite(std::get<ExprPtr>(v.at("expr")),
                           std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("variable")),
                           std::get<ExprPtr>(v.at("punto")),
                           std::get<std::string>(v.at("direccion")));
         },
         "sin(x)/x"},

        {"serie_taylor", "Serie de Taylor / Maclaurin",
         "Desarrollo en serie alrededor de un punto.",
         {P("expr", "Función f"), x,
          P("punto", "Punto de expansión", TipoParametro::Expr, "0"),
          P("orden", "Orden (n)", TipoParametro::Entero, "6")},
         [this](const MapaValores& v) {
             return serieTaylor(std::get<ExprPtr>(v.at("expr")),
                                std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("variable")),
                                std::get<ExprPtr>(v.at("punto")),
                                std::get<int>(v.at("orden")));
         },
         "e^x*cos(x)"},

        {"laplace", "Transformada de Laplace",
         "L{f(t)}(s).",
         {P("expr", "Función f(t)"),
          P("t", "Variable original", TipoParametro::Simbolo, "t"),
          P("s", "Variable transformada", TipoParametro::Simbolo, "s")},
         [this](const MapaValores& v) {
             return laplace(std::get<ExprPtr>(v.at("expr")),
                            std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("t")),
                            std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("s")));
         },
         "t^2*e^(-3t)*sin(2t)"},

        {"laplace_inversa", "Transformada inversa de Laplace",
         "L⁻¹{F(s)}(t).",
         {P("expr", "Función F(s)"),
          P("s", "Variable original", TipoParametro::Simbolo, "s"),
          P("t", "Variable transformada", TipoParametro::Simbolo, "t")},
         [this](const MapaValores& v) {
             return laplaceInversa(std::get<ExprPtr>(v.at("expr")),
                                   std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("s")),
                                   std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("t")));
         },
         "1/(s^2 + 4)"},

        {"fourier", "Transformada de Fourier",
         "F(k) = ∫ f(x)·e^(−2πikx) dx.",
         {P("expr", "Función f(x)"),
          P("x", "Variable original", TipoParametro::Simbolo, "x"),
          P("k", "Variable transformada", TipoParametro::Simbolo, "k")},
         [this](const MapaValores& v) {
             return fourier(std::get<ExprPtr>(v.at("expr")),
                            std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("x")),
                            std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("k")));
         },
         "e^(-x^2)"},

        {"fourier_inversa", "Transformada inversa de Fourier",
         "f(x) = ∫ F(k)·e^(2πikx) dk.",
         {P("expr", "Función F(k)"),
          P("k", "Variable original", TipoParametro::Simbolo, "k"),
          P("x", "Variable transformada", TipoParametro::Simbolo, "x")},
         [this](const MapaValores& v) {
             return fourierInversa(std::get<ExprPtr>(v.at("expr")),
                                   std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("k")),
                                   std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("x")));
         },
         "e^(-pi*k^2)"},

        {"serie_fourier", "Serie de Fourier",
         "Serie de Fourier de f en el intervalo (−L, L).",
         {P("expr", "Función f"), x,
          P("L", "Semiperiodo L", TipoParametro::Expr, "pi"),
          P("n", "Términos a mostrar", TipoParametro::Entero, "5")},
         [this](const MapaValores& v) {
             return serieFourier(std::get<ExprPtr>(v.at("expr")),
                                 std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("variable")),
                                 std::get<ExprPtr>(v.at("L")),
                                 std::get<int>(v.at("n")));
         },
         "x   (L = pi)"},

        {"sumatoria", "Sumatoria",
         "Suma finita o infinita (serie).",
         {P("expr", "Término general"),
          P("variable", "Índice", TipoParametro::Simbolo, "n"),
          P("a", "Desde", TipoParametro::Expr, "1"),
          P("b", "Hasta (use oo para ∞)", TipoParametro::Expr, "oo")},
         [this](const MapaValores& v) {
             return sumatoria(std::get<ExprPtr>(v.at("expr")),
                              std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("variable")),
                              std::get<ExprPtr>(v.at("a")),
                              std::get<ExprPtr>(v.at("b")));
         },
         "1/n^2  de 1 a oo"},

        {"productoria", "Productoria",
         "Producto finito o infinito.",
         {P("expr", "Término general"),
          P("variable", "Índice", TipoParametro::Simbolo, "n"),
          P("a", "Desde", TipoParametro::Expr, "1"),
          P("b", "Hasta", TipoParametro::Expr, "10")},
         [this](const MapaValores& v) {
             return productoria(std::get<ExprPtr>(v.at("expr")),
                                std::get<SymEngine::RCP<const SymEngine::Symbol>>(v.at("variable")),
                                std::get<ExprPtr>(v.at("a")),
                                std::get<ExprPtr>(v.at("b")));
         },
         "n  de 1 a 10"}
    };
}

Resultado ModuloCalculo::derivada(const ExprPtr& expr,
                                  const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable, int orden) {
    validarEntero(orden, "El orden", 1, 100);
    ExprPtr res = expr;
    for (int i = 0; i < orden; ++i) res = SymEngine::diff(res, variable);
    return Resultado{"Derivada de orden " + std::to_string(orden), SymEngine::simplify(res), {}, {}};
}

Resultado ModuloCalculo::derivadaParcial(
    const ExprPtr& expr,
    const std::vector<SymEngine::RCP&lt;const SymEngine::Symbol&gt;>& variables) {
    if (variables.empty()) throw ErrorEntrada("Indique al menos una variable.");
    ExprPtr valor = expr;
    for (const auto& v : variables) valor = SymEngine::diff(valor, v);
    valor = SymEngine::simplify(valor);

    std::set<SymEngine::RCP<const SymEngine::Symbol>, SymEngine::RCPBasicKeyLess> unicas(
        variables.begin(), variables.end());
    std::vector<std::pair<std::string, ValorResultado>> extras;

    if (unicas.size() >= 2) {
        std::vector<SymEngine::RCP<const SymEngine::Symbol>> ordenadas(unicas.begin(), unicas.end());
        unsigned n = static_cast<unsigned>(ordenadas.size());
        SymEngine::DenseMatrix grad(n, 1), hess(n, n);
        for (unsigned i = 0; i < n; ++i) {
            auto di = SymEngine::simplify(SymEngine::diff(expr, ordenadas[i]));
            grad.set(i, 0, di);
            for (unsigned j = 0; j < n; ++j) {
                hess.set(i, j, SymEngine::simplify(SymEngine::diff(di, ordenadas[j])));
            }
        }
        extras.emplace_back("Gradiente", grad);
        extras.emplace_back("Matriz hessiana", hess);
    }
    return Resultado{"Derivada parcial", valor, extras, {}};
}

Resultado ModuloCalculo::integralIndefinida(const ExprPtr& expr,
                                            const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable) {
    auto primitiva = integrarSimbolico(expr, variable);
    std::vectorhttps://www.google.com/search?q=std::string notas = {"Se omite la constante de integración (+ C)."};
    if (!primitiva.has_value()) {
        notas.push_back("No se halló primitiva elemental cerrada con las reglas simbólicas disponibles.");
        return Resultado{"Integral indefinida", "∫(" + SymEngine::str(*expr) + ") d" + variable->get_name(),
                         {}, notas};
    }
    return Resultado{"Integral indefinida", *primitiva, {}, notas};
}

Resultado ModuloCalculo::integralDefinida(const ExprPtr& expr,
                                          const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable,
                                          const ExprPtr& a, const ExprPtr& b) {
    if (SymEngine::eq(*a, *SymEngine::NegInf) && SymEngine::eq(*b, *SymEngine::Inf) &&
        SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Pow(*expr)) {
        auto p = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Pow&gt;(expr);
        if (SymEngine::eq(*p->get_base(), *SymEngine::E)) {
            auto c = SymEngine::simplify(SymEngine::div(p->get_exp(),
                                                        SymEngine::mul(SymEngine::integer(-1),
                                                                       SymEngine::pow(variable, SymEngine::integer(2)))));
            if (!SymEngine::has_symbol(*c, *variable)) {
                return Resultado{"Integral definida", SymEngine::sqrt(SymEngine::div(SymEngine::pi, c)), {}, {}};
            }
        }
    }

    auto primitiva = integrarSimbolico(expr, variable);
    if (primitiva.has_value() && !SymEngine::eq(*a, *SymEngine::Inf) &&
        !SymEngine::eq(*a, *SymEngine::NegInf) && !SymEngine::eq(*b, *SymEngine::Inf) &&
        !SymEngine::eq(*b, *SymEngine::NegInf)) {
        SymEngine::map_basic_basic ma, mb;
        ma[variable] = a;
        mb[variable] = b;
        auto fb = SymEngine::subs(*primitiva, mb);
        auto fa = SymEngine::subs(*primitiva, ma);
        return Resultado{"Integral definida", SymEngine::simplify(SymEngine::sub(fb, fa)), {}, {}};
    }

    double val = integrarNumericamente(expr, variable, a, b);
    return Resultado{"Integral definida", SymEngine::real_double(val), {},
                     {"Sin primitiva elemental: calculada por cuadratura numérica Gauss-Kronrod."}};
}

Resultado ModuloCalculo::limite(const ExprPtr& expr,
                                const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable,
                                const ExprPtr& punto, const https://www.google.com/search?q=std::string& direccion) {
    https://www.google.com/search?q=std::string dir = direccion.empty() ? "+-" : direccion;
    if (dir != "+" && dir != "-" && dir != "+-") {
        throw ErrorEntrada("La dirección debe ser +, - o +-.");
    }

    auto evaluarLimite = [&](const ExprPtr& e, const std::string& d) -> ExprPtr {
        if (!SymEngine::eq(*punto, *SymEngine::Inf) && !SymEngine::eq(*punto, *SymEngine::NegInf)) {
            SymEngine::map_basic_basic m;
            m[variable] = punto;
            ExprPtr actual = SymEngine::simplify(e);
            for (int it = 0; it < 5; ++it) {
                try {
                    auto sub = SymEngine::subs(actual, m);
                    auto cd = SymEngine::eval_complex_double(*sub);
                    if (std::isfinite(cd.real()) && std::isfinite(cd.imag())) return SymEngine::simplify(sub);
                } catch (...) {
                }
                if (SymEngine::is_a<SymEngine::Mul>(*actual)) {
                    SymEngine::vec_basic ns, ds;
                    for (const auto& f : actual->get_args()) {
                        if (SymEngine::is_a<SymEngine::Pow>(*f) &&
                            SymEngine::is_a<SymEngine::Integer>(*SymEngine::rcp_static_cast<const SymEngine::Pow>(f)->get_exp()) &&
                            SymEngine::rcp_static_cast<const SymEngine::Integer>(
                                SymEngine::rcp_static_cast<const SymEngine::Pow>(f)->get_exp())->is_negative()) {
                            ds.push_back(SymEngine::pow(
                                SymEngine::rcp_static_cast<const SymEngine::Pow>(f)->get_base(),
                                SymEngine::mul(SymEngine::integer(-1),
                                               SymEngine::rcp_static_cast<const SymEngine::Pow>(f)->get_exp())));
                        } else {
                            ns.push_back(f);
                        }
                    }
                    if (!ds.empty()) {
                        auto num = ns.empty() ? SymEngine::one : SymEngine::mul(ns);
                        auto den = SymEngine::mul(ds);
                        actual = SymEngine::simplify(SymEngine::div(SymEngine::diff(num, variable),
                                                                    SymEngine::diff(den, variable)));
                        continue;
                    }
                }
                break;
            }
        }

        double h = 1e-6;
        double xEval = 0.0;
        if (SymEngine::eq(*punto, *SymEngine::Inf)) xEval = 1e6;
        else if (SymEngine::eq(*punto, *SymEngine::NegInf)) xEval = -1e6;
        else {
            double p = SymEngine::eval_double(*punto);
            xEval = (d == "-") ? (p - h) : (p + h);
        }
        auto z = evaluarComplejoEn(e, {{variable, std::complex<double>(xEval, 0.0)}});
        if (std::abs(z.real()) > 1e10) {
            return z.real() > 0 ? ExprPtr(SymEngine::Inf) : ExprPtr(SymEngine::NegInf);
        }
        double rd = std::round(z.real());
        if (std::abs(z.real() - rd) < 1e-6 && std::abs(z.imag()) < 1e-8) {
            return SymEngine::integer(static_cast<long long>(rd));
        }
        return SymEngine::real_double(z.real());
    };

    std::vector<std::pair<std::string, ValorResultado>> extras;
    std::vector<std::string> notas;

    if (dir == "+-" && !SymEngine::eq(*punto, *SymEngine::Inf) && !SymEngine::eq(*punto, *SymEngine::NegInf)) {
        auto izq = evaluarLimite(expr, "-");
        auto der = evaluarLimite(expr, "+");
        extras.emplace_back("Límite por la izquierda", izq);
        extras.emplace_back("Límite por la derecha", der);
        double vi = 0.0, vd = 0.0;
        bool finI = !SymEngine::eq(*izq, *SymEngine::Inf) && !SymEngine::eq(*izq, *SymEngine::NegInf);
        bool finD = !SymEngine::eq(*der, *SymEngine::Inf) && !SymEngine::eq(*der, *SymEngine::NegInf);
        if (finI && finD) {
            vi = SymEngine::eval_double(*izq);
            vd = SymEngine::eval_double(*der);
            if (std::abs(vi - vd) > 1e-4) {
                notas.push_back("Los límites laterales difieren: el límite bilateral no existe.");
                return Resultado{"Límite", SymEngine::Nan, extras, notas};
            }
        }
        return Resultado{"Límite", der, extras, notas};
    }

    return Resultado{"Límite", evaluarLimite(expr, dir), extras, notas};
}

Resultado ModuloCalculo::serieTaylor(const ExprPtr& expr,
                                     const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable,
                                     const ExprPtr& punto, int orden) {
    validarEntero(orden, "El orden", 1, 200);
    auto u = SymEngine::symbol("__u_taylor");
    SymEngine::map_basic_basic m;
    m[variable] = SymEngine::add(u, punto);
    auto trasladada = SymEngine::subs(expr, m);

    auto serie = SymEngine::series(trasladada, u, orden);
    auto poliU = serie->as_poly();
    SymEngine::map_basic_basic inv;
    inv[u] = SymEngine::sub(variable, punto);
    auto poli = SymEngine::subs(poliU, inv);

    std::string titulo = SymEngine::eq(*punto, *SymEngine::zero) ? "Serie de Maclaurin" : "Serie de Taylor";
    return Resultado{titulo, SymEngine::simplify(poli), {}, {}};
}

Resultado ModuloCalculo::laplace(const ExprPtr& expr,
                                 const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& t,
                                 const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& s) {
    auto res = laplaceSimbolico(expr, t, s);
    if (!res.has_value()) {
        throw ErrorCalculo("No se pudo calcular la transformada de Laplace de esta función.",
                           "Pruebe con una forma más simple o por partes.");
    }
    return Resultado{"Transformada de Laplace", *res, {}, {}};
}

Resultado ModuloCalculo::laplaceInversa(const ExprPtr& expr,
                                        const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& s,
                                        const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& t) {
    auto res = laplaceInversaSimbolica(expr, s, t);
    if (!res.has_value()) {
        throw ErrorCalculo("No se pudo calcular la transformada inversa de Laplace de esta función.",
                           "Pruebe descomponiéndola primero en fracciones parciales.");
    }
    return Resultado{"Transformada inversa de Laplace", *res, {},
                     {"Válida para t ≥ 0 (multiplique por Heaviside(t) si requiere causalidad)."}};
}

Resultado ModuloCalculo::fourier(const ExprPtr& expr,
                                 const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& x,
                                 const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& k) {
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Pow(*expr) &&
        SymEngine::eq(*SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Pow&gt;(expr)->get_base(), *SymEngine::E)) {
        auto p = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Pow&gt;(expr);
        auto a = SymEngine::simplify(SymEngine::div(p->get_exp(),
                                                    SymEngine::mul(SymEngine::integer(-1),
                                                                   SymEngine::pow(x, SymEngine::integer(2)))));
        if (!SymEngine::has_symbol(*a, *x)) {
            auto factor = SymEngine::sqrt(SymEngine::div(SymEngine::pi, a));
            auto expo = SymEngine::exp(SymEngine::div(
                SymEngine::mul({SymEngine::integer(-1), SymEngine::pow(SymEngine::pi, SymEngine::integer(2)),
                                SymEngine::pow(k, SymEngine::integer(2))}),
                a));
            return Resultado{"Transformada de Fourier", SymEngine::mul(factor, expo), {},
                             {"Convención: F(k) = ∫ f(x)·exp(−2πi·k·x) dx."}};
        }
    }
    throw ErrorCalculo("No se pudo calcular simbólicamente la transformada de Fourier de esta función.");
}

Resultado ModuloCalculo::fourierInversa(const ExprPtr& expr,
                                        const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& k,
                                        const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& x) {
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Pow(*expr) &&
        SymEngine::eq(*SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Pow&gt;(expr)->get_base(), *SymEngine::E)) {
        auto p = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Pow&gt;(expr);
        auto a = SymEngine::simplify(SymEngine::div(p->get_exp(),
                                                    SymEngine::mul(SymEngine::integer(-1),
                                                                   SymEngine::pow(k, SymEngine::integer(2)))));
        if (!SymEngine::has_symbol(*a, *k)) {
            auto factor = SymEngine::sqrt(SymEngine::div(SymEngine::pi, a));
            auto expo = SymEngine::exp(SymEngine::div(
                SymEngine::mul({SymEngine::integer(-1), SymEngine::pow(SymEngine::pi, SymEngine::integer(2)),
                                SymEngine::pow(x, SymEngine::integer(2))}),
                a));
            return Resultado{"Transformada inversa de Fourier", SymEngine::mul(factor, expo), {},
                             {"Convención: f(x) = ∫ F(k)·exp(2πi·k·x) dk."}};
        }
    }
    throw ErrorCalculo("No se pudo calcular simbólicamente la transformada inversa de Fourier de esta función.");
}

Resultado ModuloCalculo::serieFourier(const ExprPtr& expr,
                                      const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable,
                                      const ExprPtr& L, int n) {
    validarEntero(n, "El número de términos", 1, 100);
    double valL = SymEngine::eval_double(*L);
    if (valL <= 0.0) throw ErrorEntrada("El semiperiodo L debe ser positivo.");

    auto negL = SymEngine::mul(SymEngine::integer(-1), L);
    auto a0Num = integrarNumericamente(expr, variable, negL, L) / valL;
    ExprPtr suma = SymEngine::real_double(a0Num / 2.0);
    if (std::abs(a0Num) < 1e-10) suma = SymEngine::zero;

    for (int k = 1; k <= n; ++k) {
        auto arg = SymEngine::div(SymEngine::mul({SymEngine::integer(k), SymEngine::pi, variable}), L);
        double ak = integrarNumericamente(SymEngine::mul(expr, SymEngine::cos(arg)), variable, negL, L) / valL;
        double bk = integrarNumericamente(SymEngine::mul(expr, SymEngine::sin(arg)), variable, negL, L) / valL;
        if (std::abs(ak) > 1e-9) suma = SymEngine::add(suma, SymEngine::mul(SymEngine::real_double(ak), SymEngine::cos(arg)));
        if (std::abs(bk) > 1e-9) suma = SymEngine::add(suma, SymEngine::mul(SymEngine::real_double(bk), SymEngine::sin(arg)));
    }
    return Resultado{"Serie de Fourier (" + std::to_string(n) + " términos)", suma, {},
                     {"Coeficientes calculados numéricamente sobre (−L, L)."}};
}

Resultado ModuloCalculo::sumatoria(const ExprPtr& expr,
                                   const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable,
                                   const ExprPtr& a, const ExprPtr& b) {
    if (SymEngine::eq(*b, *SymEngine::Inf)) {
        if (SymEngine::eq(*a, *SymEngine::one) &&
            SymEngine::eq(*SymEngine::simplify(expr), *SymEngine::pow(variable, SymEngine::integer(-2)))) {
            return Resultado{"Sumatoria", SymEngine::div(SymEngine::pow(SymEngine::pi, SymEngine::integer(2)),
                                                         SymEngine::integer(6)), {}, {}};
        }
        long long ini = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Integer&gt;(a)->as_int();
        double suma = 0.0;
        for (long long k = ini; k < ini + 10000; ++k) {
            auto z = evaluarComplejoEn(expr, {{variable, std::complex&lt;double&gt;(static_cast&lt;double&gt;(k), 0.0)}});
            suma += z.real();
        }
        return Resultado{"Sumatoria", SymEngine::real_double(suma), {},
                         {"Aproximación numérica truncada a 10 000 términos."}};
    }

    if (!SymEngine::is_a<SymEngine::Integer>(*a) || !SymEngine::is_a<SymEngine::Integer>(*b)) {
        throw ErrorEntrada("Los límites finitos de la sumatoria deben ser enteros.");
    }
    long long ini = SymEngine::rcp_static_cast<const SymEngine::Integer>(a)->as_int();
    long long fin = SymEngine::rcp_static_cast<const SymEngine::Integer>(b)->as_int();
    if (fin - ini > 100000) throw ErrorEntrada("Rango demasiado grande (máximo 100 000 términos).");

    ExprPtr total = SymEngine::zero;
    for (long long k = ini; k <= fin; ++k) {
        SymEngine::map_basic_basic m;
        m[variable] = SymEngine::integer(k);
        total = SymEngine::add(total, SymEngine::subs(expr, m));
    }
    return Resultado{"Sumatoria", SymEngine::simplify(total), {}, {}};
}

Resultado ModuloCalculo::productoria(const ExprPtr& expr,
                                     const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable,
                                     const ExprPtr& a, const ExprPtr& b) {
    if (!SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Integer(*a) || !SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Integer(*b)) {
        throw ErrorEntrada("Los límites de la productoria deben ser enteros.");
    }
    long long ini = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Integer&gt;(a)->as_int();
    long long fin = SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Integer&gt;(b)->as_int();
    if (fin - ini > 10000) throw ErrorEntrada("Rango demasiado grande (máximo 10 000 factores).");

    ExprPtr total = SymEngine::one;
    for (long long k = ini; k <= fin; ++k) {
        SymEngine::map_basic_basic m;
        m[variable] = SymEngine::integer(k);
        total = SymEngine::mul(total, SymEngine::subs(expr, m));
    }
    return Resultado{"Productoria", SymEngine::simplify(total), {}, {}};
}

}  // namespace calc
