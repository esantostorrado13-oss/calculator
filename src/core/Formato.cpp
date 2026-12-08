#include "calc/core/Formato.hpp"
#include "calc/core/Parser.hpp"

#include <boost/multiprecision/cpp_dec_float.hpp>
#include <symengine/add.h>
#include <symengine/complex.h>
#include <symengine/complex_double.h>
#include <symengine/constants.h>
#include <symengine/functions.h>
#include <symengine/integer.h>
#include <symengine/logic.h>
#include <symengine/mul.h>
#include <symengine/pow.h>
#include <symengine/printers.h>
#include <symengine/rational.h>
#include <symengine/real_double.h>
#include <symengine/sets.h>
#include <symengine/simplify.h>
#include <symengine/symbol.h>
#include <symengine/visitor.h>

#include &lt;algorithm&gt;
#include &lt;cmath&gt;
#include &lt;complex&gt;
#include &lt;iomanip&gt;
#include &lt;sstream&gt;
#include &lt;vector&gt;

namespace calc {

using BigFloat = boost::multiprecision::number<boost::multiprecision::cpp_dec_float<0>>;
using BigComplex = std::complex&lt;BigFloat&gt;;

namespace {

BigFloat piAltaPrecision(unsigned int digitos) {
    BigFloat::default_precision(digitos + 20);
    BigFloat a = 1;
    BigFloat b = BigFloat(1) / sqrt(BigFloat(2));
    BigFloat t = BigFloat(1) / BigFloat(4);
    BigFloat p = 1;
    for (int i = 0; i < 12; ++i) {
        BigFloat an = (a + b) / 2;
        BigFloat bn = sqrt(a * b);
        BigFloat diff = a - an;
        t -= p * diff * diff;
        a = an;
        b = bn;
        p *= 2;
    }
    BigFloat s = a + b;
    return (s * s) / (4 * t);
}

BigComplex evaluarBigComplex(const ExprPtr& expr, unsigned int digitos) {
    using namespace SymEngine;
    BigFloat::default_precision(digitos + 20);

    if (is_a<Integer>(*expr)) {
        const auto& val = rcp_static_cast<const Integer>(expr)->as_integer_class();
        return BigComplex(BigFloat(val.get_str()), BigFloat(0));
    }
    if (is_a<Rational>(*expr)) {
        const auto& rat = rcp_static_cast<const Rational>(expr)->as_rational_class();
        BigFloat num(get_num(rat).get_str());
        BigFloat den(get_den(rat).get_str());
        return BigComplex(num / den, BigFloat(0));
    }
    if (is_a<RealDouble>(*expr)) {
        return BigComplex(BigFloat(rcp_static_cast<const RealDouble>(expr)->as_double()), BigFloat(0));
    }
    if (is_a<Complex>(*expr)) {
        auto c = rcp_static_cast<const Complex>(expr);
        auto re = evaluarBigComplex(c->real_part(), digitos).real();
        auto im = evaluarBigComplex(c->imaginary_part(), digitos).real();
        return BigComplex(re, im);
    }
    if (is_a<ComplexDouble>(*expr)) {
        auto c = rcp_static_cast<const ComplexDouble>(expr)->as_complex_double();
        return BigComplex(BigFloat(c.real()), BigFloat(c.imag()));
    }
    if (is_a<Constant>(*expr)) {
        auto nombre = rcp_static_cast<const Constant>(expr)->get_name();
        if (nombre == "pi") return BigComplex(piAltaPrecision(digitos), BigFloat(0));
        if (nombre == "E") return BigComplex(exp(BigFloat(1)), BigFloat(0));
        if (nombre == "EulerGamma") return BigComplex(BigFloat("0.577215664901532860606512090082402431"), BigFloat(0));
        if (nombre == "Catalan") return BigComplex(BigFloat("0.915965594177219015054603514932384111"), BigFloat(0));
        if (nombre == "GoldenRatio") return BigComplex((BigFloat(1) + sqrt(BigFloat(5))) / 2, BigFloat(0));
    }
    if (eq(*expr, *I)) {
        return BigComplex(BigFloat(0), BigFloat(1));
    }
    if (is_a<Add>(*expr)) {
        BigComplex acc(0, 0);
        for (const auto& arg : expr->get_args()) {
            acc += evaluarBigComplex(arg, digitos);
        }
        return acc;
    }
    if (is_a<Mul>(*expr)) {
        BigComplex acc(1, 0);
        for (const auto& arg : expr->get_args()) {
            acc *= evaluarBigComplex(arg, digitos);
        }
        return acc;
    }
    if (is_a<Pow>(*expr)) {
        auto base = evaluarBigComplex(rcp_static_cast<const Pow>(expr)->get_base(), digitos);
        auto expo = evaluarBigComplex(rcp_static_cast<const Pow>(expr)->get_exp(), digitos);
        if (base.imag() == 0 && expo.imag() == 0 && base.real() >= 0) {
            return BigComplex(pow(base.real(), expo.real()), BigFloat(0));
        }
        BigFloat r = sqrt(base.real() * base.real() + base.imag() * base.imag());
        if (r == 0) return BigComplex(0, 0);
        BigFloat theta = atan2(base.imag(), base.real());
        BigComplex logBase(log(r), theta);
        BigComplex w = expo * logBase;
        BigFloat ew = exp(w.real());
        return BigComplex(ew * cos(w.imag()), ew * sin(w.imag()));
    }

    auto evalCompleja = [&](const ExprPtr& arg, auto fnReal, auto fnCompleja) -> BigComplex {
        BigComplex z = evaluarBigComplex(arg, digitos);
        if (abs(z.imag()) == 0) {
            return BigComplex(fnReal(z.real()), BigFloat(0));
        }
        return fnCompleja(z);
    };

    if (is_a<Sin>(*expr)) {
        return evalCompleja(
            expr->get_args()[0],
            [](const BigFloat& x) { return sin(x); },
            [](const BigComplex& z) {
                return BigComplex(sin(z.real()) * cosh(z.imag()), cos(z.real()) * sinh(z.imag()));
            });
    }
    if (is_a<Cos>(*expr)) {
        return evalCompleja(
            expr->get_args()[0],
            [](const BigFloat& x) { return cos(x); },
            [](const BigComplex& z) {
                return BigComplex(cos(z.real()) * cosh(z.imag()), -sin(z.real()) * sinh(z.imag()));
            });
    }
    if (is_a<Tan>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        if (abs(z.imag()) == 0) return BigComplex(tan(z.real()), BigFloat(0));
        BigComplex s(sin(z.real()) * cosh(z.imag()), cos(z.real()) * sinh(z.imag()));
        BigComplex c(cos(z.real()) * cosh(z.imag()), -sin(z.real()) * sinh(z.imag()));
        return s / c;
    }
    if (is_a<Cot>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        if (abs(z.imag()) == 0) return BigComplex(BigFloat(1) / tan(z.real()), BigFloat(0));
        BigComplex s(sin(z.real()) * cosh(z.imag()), cos(z.real()) * sinh(z.imag()));
        BigComplex c(cos(z.real()) * cosh(z.imag()), -sin(z.real()) * sinh(z.imag()));
        return c / s;
    }
    if (is_a<Log>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        if (abs(z.imag()) == 0 && z.real() > 0) return BigComplex(log(z.real()), BigFloat(0));
        BigFloat r = sqrt(z.real() * z.real() + z.imag() * z.imag());
        BigFloat theta = atan2(z.imag(), z.real());
        return BigComplex(log(r), theta);
    }
    if (is_a<ASin>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        if (abs(z.imag()) == 0 && abs(z.real()) <= 1) return BigComplex(asin(z.real()), BigFloat(0));
        throw std::runtime_error("Arcsen complejo fuera de rango real");
    }
    if (is_a<ACos>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        if (abs(z.imag()) == 0 && abs(z.real()) <= 1) return BigComplex(acos(z.real()), BigFloat(0));
        throw std::runtime_error("Arccos complejo fuera de rango real");
    }
    if (is_a<ATan>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        if (abs(z.imag()) == 0) return BigComplex(atan(z.real()), BigFloat(0));
        throw std::runtime_error("Arctan complejo no soportado");
    }
    if (is_a<Sinh>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        return BigComplex(sinh(z.real()) * cos(z.imag()), cosh(z.real()) * sin(z.imag()));
    }
    if (is_a<Cosh>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        return BigComplex(cosh(z.real()) * cos(z.imag()), sinh(z.real()) * sin(z.imag()));
    }
    if (is_a<Tanh>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        if (abs(z.imag()) == 0) return BigComplex(tanh(z.real()), BigFloat(0));
        BigComplex s(sinh(z.real()) * cos(z.imag()), cosh(z.real()) * sin(z.imag()));
        BigComplex c(cosh(z.real()) * cos(z.imag()), sinh(z.real()) * sin(z.imag()));
        return s / c;
    }
    if (is_a<Abs>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        return BigComplex(sqrt(z.real() * z.real() + z.imag() * z.imag()), BigFloat(0));
    }
    if (is_a<Floor>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        return BigComplex(floor(z.real()), BigFloat(0));
    }
    if (is_a<Ceiling>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        return BigComplex(ceil(z.real()), BigFloat(0));
    }
    if (is_a<Gamma>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        if (abs(z.imag()) == 0) return BigComplex(tgamma(z.real()), BigFloat(0));
    }
    if (is_a<Erf>(*expr)) {
        BigComplex z = evaluarBigComplex(expr->get_args()[0], digitos);
        if (abs(z.imag()) == 0) return BigComplex(erf(z.real()), BigFloat(0));
    }

    auto cd = SymEngine::eval_complex_double(*expr);
    return BigComplex(BigFloat(cd.real()), BigFloat(cd.imag()));
}

https://www.google.com/search?q=std::string formatearBigFloat(const BigFloat& x, int digitos) {
    BigFloat tol = pow(BigFloat(10), -static_cast&lt;int&gt;(digitos) + 2);
    if (abs(x) < tol) return "0";
    std::ostringstream oss;
    oss << std::setprecision(digitos) << x;
    https://www.google.com/search?q=std::string s = oss.str();
    if (s.find('.') != https://www.google.com/search?q=std::string::npos && s.find('e') == https://www.google.com/search?q=std::string::npos && s.find('E') == https://www.google.com/search?q=std::string::npos) {
        while (!s.empty() && s.back() == '0') s.pop_back();
        if (!s.empty() && s.back() == '.') s.pop_back();
    }
    return s;
}

https://www.google.com/search?q=std::string formatearBigComplex(const BigComplex& z, int digitos) {
    BigFloat tol = pow(BigFloat(10), -static_cast&lt;int&gt;(digitos) + 2);
    bool realCero = abs(z.real()) < tol;
    bool imagCero = abs(z.imag()) < tol;
    if (realCero && imagCero) return "0";
    if (imagCero) return formatearBigFloat(z.real(), digitos);
    if (realCero) {
        https://www.google.com/search?q=std::string im = formatearBigFloat(abs(z.imag()), digitos);
        if (im == "1") return z.imag() < 0 ? "-i" : "i";
        return (z.imag() < 0 ? "-" : "") + im + "*i";
    }
    https://www.google.com/search?q=std::string re = formatearBigFloat(z.real(), digitos);
    https://www.google.com/search?q=std::string im = formatearBigFloat(abs(z.imag()), digitos);
    https://www.google.com/search?q=std::string signo = z.imag() < 0 ? " - " : " + ";
    if (im == "1") return re + signo + "i";
    return re + signo + im + "*i";
}

bool esNumericoPuro(const ExprPtr& expr) {
    if (!expr) return false;
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Integer(*expr) ||
        SymEngine::is_ahttps://www.google.com/search?q=SymEngine::RealDouble(*expr)) {
        return false;
    }
    if (SymEngine::eq(*expr, *SymEngine::Inf) ||
        SymEngine::eq(*expr, *SymEngine::NegInf) ||
        SymEngine::eq(*expr, *SymEngine::Nan) ||
        SymEngine::eq(*expr, *SymEngine::ComplexInf)) {
        return false;
    }
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::BooleanAtom(*expr) ||
        SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Relational(*expr) ||
        SymEngine::is_ahttps://www.google.com/search?q=SymEngine::And(*expr) ||
        SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Set(*expr)) {
        return false;
    }
    auto syms = SymEngine::free_symbols(*expr);
    return syms.empty();
}

struct Bloque2D {
    std::vectorhttps://www.google.com/search?q=std::string lineas;
    int ancho = 0;
    int lineaBase = 0;
};

int anchoUtf8(const https://www.google.com/search?q=std::string& s) {
    int n = 0;
    for (unsigned char c : s) {
        if ((c & 0xC0) != 0x80) ++n;
    }
    return n;
}

https://www.google.com/search?q=std::string repetirUtf8(const https://www.google.com/search?q=std::string& ch, int veces) {
    https://www.google.com/search?q=std::string r;
    for (int i = 0; i < veces; ++i) r += ch;
    return r;
}

Bloque2D bloqueTexto(const https://www.google.com/search?q=std::string& s) {
    return {{s}, anchoUtf8(s), 0};
}

Bloque2D concatenarHorizontal(const Bloque2D& a, const Bloque2D& b, const https://www.google.com/search?q=std::string& sep = "") {
    int arriba = std::max(a.lineaBase, b.lineaBase);
    int abajo = std::max(static_cast&lt;int&gt;(a.lineas.size()) - 1 - a.lineaBase,
                         static_cast&lt;int&gt;(b.lineas.size()) - 1 - b.lineaBase);
    int total = arriba + 1 + abajo;
    int sepW = anchoUtf8(sep);
    Bloque2D res;
    res.lineaBase = arriba;
    res.ancho = a.ancho + sepW + b.ancho;
    res.lineas.resize(total);

    for (int r = 0; r < total; ++r) {
        int ia = r - (arriba - a.lineaBase);
        int ib = r - (arriba - b.lineaBase);
        std::string sa = (ia >= 0 && ia < static_cast<int>(a.lineas.size()))
                             ? a.lineas[ia]
                             : std::string(a.ancho, ' ');
        int padA = a.ancho - anchoUtf8(sa);
        if (padA > 0) sa += std::string(padA, ' ');

        std::string sb = (ib >= 0 && ib < static_cast<int>(b.lineas.size()))
                             ? b.lineas[ib]
                             : std::string(b.ancho, ' ');
        int padB = b.ancho - anchoUtf8(sb);
        if (padB > 0) sb += std::string(padB, ' ');

        res.lineas[r] = sa + sep + sb;
    }
    return res;
}

Bloque2D apilarFraccion(const Bloque2D& num, const Bloque2D& den) {
    int w = std::max(num.ancho, den.ancho);
    Bloque2D res;
    res.ancho = w;
    res.lineaBase = static_cast&lt;int&gt;(num.lineas.size());

    auto centrar = [w](const std::string& s) {
        int sw = anchoUtf8(s);
        int izq = (w - sw) / 2;
        int der = w - sw - izq;
        return std::string(izq, ' ') + s + std::string(der, ' ');
    };
    for (const auto& l : num.lineas) res.lineas.push_back(centrar(l));
    res.lineas.push_back(repetirUtf8("─", w));
    for (const auto& l : den.lineas) res.lineas.push_back(centrar(l));
    return res;
}

https://www.google.com/search?q=std::string aSuperindice(const https://www.google.com/search?q=std::string& s) {
    https://www.google.com/search?q=std::string out;
    for (char c : s) {
        switch (c) {
            case '0': out += "⁰"; break;
            case '1': out += "¹"; break;
            case '2': out += "²"; break;
            case '3': out += "³"; break;
            case '4': out += "⁴"; break;
            case '5': out += "⁵"; break;
            case '6': out += "⁶"; break;
            case '7': out += "⁷"; break;
            case '8': out += "⁸"; break;
            case '9': out += "⁹"; break;
            case '-': out += "⁻"; break;
            case '+': out += "⁺"; break;
            case '(': out += "⁽"; break;
            case ')': out += "⁾"; break;
            case 'n': out += "ⁿ"; break;
            case 'i': out += "ⁱ"; break;
            default: return "";
        }
    }
    return out;
}

Bloque2D renderizar2D(const ExprPtr& expr, int precedenciaPadre = 0);

Bloque2D envolverParentesis(const Bloque2D& b) {
    if (b.lineas.size() == 1) {
        return bloqueTexto("(" + b.lineas[0] + ")");
    }
    Bloque2D izq, der;
    izq.ancho = 1;
    der.ancho = 1;
    izq.lineaBase = b.lineaBase;
    der.lineaBase = b.lineaBase;
    for (size_t i = 0; i < b.lineas.size(); ++i) {
        if (i == 0) {
            izq.lineas.push_back("⎛");
            der.lineas.push_back("⎞");
        } else if (i + 1 == b.lineas.size()) {
            izq.lineas.push_back("⎝");
            der.lineas.push_back("⎠");
        } else {
            izq.lineas.push_back("⎜");
            der.lineas.push_back("⎟");
        }
    }
    return concatenarHorizontal(concatenarHorizontal(izq, b), der);
}

Bloque2D renderizar2D(const ExprPtr& expr, int precedenciaPadre) {
    using namespace SymEngine;
    if (!expr) return bloqueTexto("?");

    if (is_a<Integer>(*expr)) {
        return bloqueTexto(SymEngine::str(*expr));
    }
    if (is_a<Rational>(*expr)) {
        const auto& r = rcp_static_cast<const Rational>(expr)->as_rational_class();
        auto num = bloqueTexto(get_num(r).get_str());
        auto den = bloqueTexto(get_den(r).get_str());
        return apilarFraccion(num, den);
    }
    if (is_a<Constant>(*expr)) {
        auto nombre = rcp_static_cast<const Constant>(expr)->get_name();
        if (nombre == "pi") return bloqueTexto("π");
        if (nombre == "E") return bloqueTexto("e");
        return bloqueTexto(nombre);
    }
    if (eq(*expr, *Inf)) return bloqueTexto("∞");
    if (eq(*expr, *NegInf)) return bloqueTexto("-∞");
    if (eq(*expr, *I)) return bloqueTexto("i");
    if (is_a<Symbol>(*expr)) {
        return bloqueTexto(rcp_static_cast<const Symbol>(expr)->get_name());
    }
    if (is_a<Complex>(*expr)) {
        auto c = rcp_static_cast<const Complex>(expr);
        return renderizar2D(add(c->real_part(), mul(c->imaginary_part(), I)), precedenciaPadre);
    }

    if (is_a<Add>(*expr)) {
        const auto& args = expr->get_args();
        Bloque2D acc = renderizar2D(args[0], 1);
        for (size_t i = 1; i < args.size(); ++i) {
            std::string s = SymEngine::str(*args[i]);
            if (!s.empty() && s[0] == '-') {
                Bloque2D neg = renderizar2D(mul(integer(-1), args[i]), 1);
                acc = concatenarHorizontal(acc, neg, " - ");
            } else {
                acc = concatenarHorizontal(acc, renderizar2D(args[i], 1), " + ");
            }
        }
        return precedenciaPadre > 1 ? envolverParentesis(acc) : acc;
    }

    if (is_a<Mul>(*expr)) {
        vec_basic nums, dens;
        bool negativo = false;
        for (const auto& arg : expr->get_args()) {
            if (is_a<Integer>(*arg) && eq(*arg, *integer(-1))) {
                negativo = !negativo;
            } else if (is_a<Rational>(*arg)) {
                const auto& r = rcp_static_cast<const Rational>(arg)->as_rational_class();
                auto n = get_num(r);
                auto d = get_den(r);
                if (n < 0) {
                    negativo = !negativo;
                    n = -n;
                }
                if (n != 1) nums.push_back(integer(n));
                if (d != 1) dens.push_back(integer(d));
            } else if (is_a<Pow>(*arg)) {
                auto p = rcp_static_cast<const Pow>(arg);
                std::string es = SymEngine::str(*p->get_exp());
                if (!es.empty() && es[0] == '-') {
                    dens.push_back(pow(p->get_base(), mul(integer(-1), p->get_exp())));
                } else {
                    nums.push_back(arg);
                }
            } else {
                nums.push_back(arg);
            }
        }
        auto construirProd = [](const vec_basic& v) -> Bloque2D {
            if (v.empty()) return bloqueTexto("1");
            Bloque2D b = renderizar2D(v[0], 2);
            for (size_t i = 1; i < v.size(); ++i) {
                b = concatenarHorizontal(b, renderizar2D(v[i], 2), "·");
            }
            return b;
        };
        Bloque2D cuerpo = dens.empty() ? construirProd(nums)
                                       : apilarFraccion(construirProd(nums), construirProd(dens));
        if (negativo) {
            cuerpo = concatenarHorizontal(bloqueTexto("-"), cuerpo);
        }
        return (precedenciaPadre > 2 && dens.empty()) ? envolverParentesis(cuerpo) : cuerpo;
    }

    if (is_a<Pow>(*expr)) {
        auto p = rcp_static_cast<const Pow>(expr);
        if (eq(*p->get_exp(), *div(one, integer(2)))) {
            Bloque2D sub = renderizar2D(p->get_base(), 0);
            if (sub.lineas.size() == 1) {
                return bloqueTexto("√(" + sub.lineas[0] + ")");
            }
        }
        Bloque2D base = renderizar2D(p->get_base(), 3);
        std::string expStr = SymEngine::str(*p->get_exp());
        std::string sup = aSuperindice(expStr);
        if (!sup.empty() && base.lineas.size() == 1) {
            return concatenarHorizontal(base, bloqueTexto(sup));
        }
        return concatenarHorizontal(base, renderizar2D(p->get_exp(), 3), "^");
    }

    if (is_a<FiniteSet>(*expr)) {
        const auto& elems = rcp_static_cast<const FiniteSet>(expr)->get_container();
        if (elems.empty()) return bloqueTexto("∅");
        Bloque2D b = bloqueTexto("{");
        bool primero = true;
        for (const auto& e : elems) {
            if (!primero) b = concatenarHorizontal(b, bloqueTexto(", "));
            b = concatenarHorizontal(b, renderizar2D(e, 0));
            primero = false;
        }
        return concatenarHorizontal(b, bloqueTexto("}"));
    }

    std::string s = SymEngine::str(*expr);
    auto reemplazar = [&](const std::string& a, const std::string& b) {
        size_t pos = 0;
        while ((pos = s.find(a, pos)) != std::string::npos) {
            s.replace(pos, a.size(), b);
            pos += b.size();
        }
    };
    reemplazar("pi", "π");
    reemplazar("oo", "∞");
    reemplazar("I", "i");
    return bloqueTexto(s);
}

https://www.google.com/search?q=std::string renderizarMatriz2D(const https://www.google.com/search?q=SymEngine::DenseMatrix& m) {
    unsigned r = m.nrows();
    unsigned c = m.ncols();
    if (r == 0 || c == 0) return "[]";
    std::vectorstd::vectorhttps://www.google.com/search?q=std::string celdas(r, std::vectorhttps://www.google.com/search?q=std::string(c));
    std::vector&lt;int&gt; anchos(c, 0);
    for (unsigned i = 0; i < r; ++i) {
        for (unsigned j = 0; j < c; ++j) {
            celdas[i][j] = SymEngine::str(*m.get(i, j));
            anchos[j] = std::max(anchos[j], anchoUtf8(celdas[i][j]));
        }
    }
    std::ostringstream oss;
    for (unsigned i = 0; i < r; ++i) {
        https://www.google.com/search?q=std::string izq = (r == 1) ? "[" : (i == 0 ? "⎡" : (i + 1 == r ? "⎣" : "⎢"));
        https://www.google.com/search?q=std::string der = (r == 1) ? "]" : (i == 0 ? "⎤" : (i + 1 == r ? "⎦" : "⎥"));
        oss << izq << " ";
        for (unsigned j = 0; j < c; ++j) {
            int pad = anchos[j] - anchoUtf8(celdas[i][j]);
            oss << https://www.google.com/search?q=std::string(pad, ' ') << celdas[i][j];
            if (j + 1 < c) oss << "  ";
        }
        oss << " " << der;
        if (i + 1 < r) oss << "\n";
    }
    return oss.str();
}

}  // namespace

std::optional&lt;ValorResultado&gt; aproximar(const ValorResultado& valor, int digitos) {
    try {
        if (std::holds_alternativehttps://www.google.com/search?q=std::string(valor)) {
            return std::nullopt;
        }
        if (std::holds_alternativestd::vector\&lt;ExprPtr\&gt;(valor)) {
            const auto& lista = std::getstd::vector\&lt;ExprPtr\&gt;(valor);
            if (lista.empty()) return std::nullopt;
            std::vector&lt;ExprPtr&gt; aproxLista;
            bool cambio = false;
            for (const auto& e : lista) {
                if (esNumericoPuro(e)) {
                    auto z = evaluarBigComplex(e, static_cast&lt;unsigned int&gt;(digitos));
                    aproxLista.push_back(SymEngine::symbol(formatearBigComplex(z, digitos)));
                    cambio = true;
                } else {
                    aproxLista.push_back(e);
                }
            }
            if (!cambio) return std::nullopt;
            return ValorResultado(aproxLista);
        }
        if (std::holds_alternativehttps://www.google.com/search?q=SymEngine::DenseMatrix(valor)) {
            const auto& m = std::gethttps://www.google.com/search?q=SymEngine::DenseMatrix(valor);
            for (unsigned i = 0; i < m.nrows(); ++i) {
                for (unsigned j = 0; j < m.ncols(); ++j) {
                    if (!SymEngine::free_symbols(*m.get(i, j)).empty()) return std::nullopt;
                }
            }
            https://www.google.com/search?q=SymEngine::DenseMatrix res(m.nrows(), m.ncols());
            bool cambio = false;
            for (unsigned i = 0; i < m.nrows(); ++i) {
                for (unsigned j = 0; j < m.ncols(); ++j) {
                    auto elem = m.get(i, j);
                    if (esNumericoPuro(elem)) {
                        auto z = evaluarBigComplex(elem, static_cast&lt;unsigned int&gt;(digitos));
                        res.set(i, j, SymEngine::symbol(formatearBigComplex(z, digitos)));
                        cambio = true;
                    } else {
                        res.set(i, j, elem);
                    }
                }
            }
            if (!cambio) return std::nullopt;
            return ValorResultado(res);
        }

        const auto& expr = std::get<ExprPtr>(valor);
        if (SymEngine::is_a<SymEngine::FiniteSet>(*expr)) {
            const auto& cont = SymEngine::rcp_static_cast<const SymEngine::FiniteSet>(expr)->get_container();
            SymEngine::set_basic nuevos;
            bool cambio = false;
            for (const auto& e : cont) {
                if (esNumericoPuro(e)) {
                    auto z = evaluarBigComplex(e, static_cast<unsigned int>(digitos));
                    nuevos.insert(SymEngine::symbol(formatearBigComplex(z, digitos)));
                    cambio = true;
                } else {
                    nuevos.insert(e);
                }
            }
            if (!cambio) return std::nullopt;
            return ValorResultado(SymEngine::finiteset(nuevos));
        }
        if (esNumericoPuro(expr)) {
            auto z = evaluarBigComplex(expr, static_cast<unsigned int>(digitos));
            return ValorResultado(formatearBigComplex(z, digitos));
        }
    } catch (...) {
        return std::nullopt;
    }
    return std::nullopt;
}

https://www.google.com/search?q=std::string textoExacto(const ValorResultado& valor, bool bonito) {
    if (std::holds_alternativehttps://www.google.com/search?q=std::string(valor)) {
        return std::gethttps://www.google.com/search?q=std::string(valor);
    }
    if (std::holds_alternativehttps://www.google.com/search?q=SymEngine::DenseMatrix(valor)) {
        const auto& m = std::gethttps://www.google.com/search?q=SymEngine::DenseMatrix(valor);
        if (bonito) return renderizarMatriz2D(m);
        std::ostringstream oss;
        oss << "[";
        for (unsigned i = 0; i < m.nrows(); ++i) {
            if (i > 0) oss << "; ";
            oss << "[";
            for (unsigned j = 0; j < m.ncols(); ++j) {
                if (j > 0) oss << ", ";
                oss << SymEngine::str(*m.get(i, j));
            }
            oss << "]";
        }
        oss << "]";
        return oss.str();
    }
    if (std::holds_alternativestd::vector\&lt;ExprPtr\&gt;(valor)) {
        const auto& v = std::getstd::vector\&lt;ExprPtr\&gt;(valor);
        std::ostringstream oss;
        oss << "[";
        for (size_t i = 0; i < v.size(); ++i) {
            if (i > 0) oss << ", ";
            oss << SymEngine::str(*v[i]);
        }
        oss << "]";
        return oss.str();
    }

    const auto& expr = std::get<ExprPtr>(valor);
    if (!expr) return "";
    if (bonito) {
        auto bloque = renderizar2D(expr);
        std::ostringstream oss;
        for (size_t i = 0; i < bloque.lineas.size(); ++i) {
            if (i > 0) oss << "\n";
            oss << bloque.lineas[i];
        }
        return oss.str();
    }
    return SymEngine::str(*expr);
}

https://www.google.com/search?q=std::string textoLatex(const ValorResultado& valor) {
    if (std::holds_alternativehttps://www.google.com/search?q=std::string(valor)) {
        return std::gethttps://www.google.com/search?q=std::string(valor);
    }
    if (std::holds_alternativehttps://www.google.com/search?q=SymEngine::DenseMatrix(valor)) {
        const auto& m = std::gethttps://www.google.com/search?q=SymEngine::DenseMatrix(valor);
        std::ostringstream oss;
        oss << "\\begin{bmatrix} ";
        for (unsigned i = 0; i < m.nrows(); ++i) {
            if (i > 0) oss << " \\\\ ";
            for (unsigned j = 0; j < m.ncols(); ++j) {
                if (j > 0) oss << " & ";
                oss << SymEngine::latex(*m.get(i, j));
            }
        }
        oss << " \\end{bmatrix}";
        return oss.str();
    }
    if (std::holds_alternativestd::vector\&lt;ExprPtr\&gt;(valor)) {
        const auto& v = std::getstd::vector\&lt;ExprPtr\&gt;(valor);
        std::ostringstream oss;
        oss << "\\left[ ";
        for (size_t i = 0; i < v.size(); ++i) {
            if (i > 0) oss << ",\\; ";
            oss << SymEngine::latex(*v[i]);
        }
        oss << " \\right]";
        return oss.str();
    }
    const auto& expr = std::get&lt;ExprPtr&gt;(valor);
    return expr ? SymEngine::latex(*expr) : "";
}

bool sonEquivalentes(const ValorResultado& a, const ValorResultado& b) {
    return textoExacto(a, false) == textoExacto(b, false);
}

https://www.google.com/search?q=std::string textoResultado(const Resultado& res, const Configuracion& config) {
    std::ostringstream oss;
    oss << "━━ " << res.titulo << " ━━\n\n";

    auto escribirBloque = [&](const std::string& etiqueta, const ValorResultado& val) {
        oss << etiqueta << ":\n";
        if (std::holds_alternative<std::string>(val)) {
            oss << std::get<std::string>(val) << "\n\n";
            return;
        }
        oss << textoExacto(val, config.formatoBonito) << "\n";
        auto aprox = aproximar(val, config.digitos);
        if (aprox.has_value() && !sonEquivalentes(*aprox, val)) {
            oss << "≈ aproximación (" << config.digitos << " dígitos):\n";
            oss << textoExacto(*aprox, config.formatoBonito) << "\n";
        }
        if (config.mostrarLatex) {
            oss << "LaTeX:\n" << textoLatex(val) << "\n";
        }
        oss << "\n";
    };

    escribirBloque("Resultado exacto", res.valor);
    for (const auto& [etiq, val] : res.extras) {
        escribirBloque(etiq, val);
    }
    for (const auto& nota : res.notas) {
        oss << "ℹ " << nota << "\n";
    }

    std::string salida = oss.str();
    while (!salida.empty() && salida.back() == '\n') salida.pop_back();
    return salida + "\n";
}

Resultado evaluarRapido(Analizador& analizador, const https://www.google.com/search?q=std::string& texto) {
    auto objeto = analizador.analizar(texto);
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Relational(*objeto) ||
        SymEngine::is_ahttps://www.google.com/search?q=SymEngine::And(*objeto)) {
        return Resultado{"Cálculo rápido", objeto, {}, {}};
    }
    return Resultado{"Cálculo rápido", SymEngine::simplify(objeto), {}, {}};
}

}  // namespace calc
