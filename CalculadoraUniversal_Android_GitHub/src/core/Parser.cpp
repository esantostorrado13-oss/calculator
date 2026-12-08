#include "calc/core/Parser.hpp"
#include "calc/core/ModuloBase.hpp"

#include <symengine/add.h>
#include <symengine/constants.h>
#include <symengine/functions.h>
#include <symengine/integer.h>
#include <symengine/logic.h>
#include <symengine/mul.h>
#include <symengine/ntheory.h>
#include <symengine/pow.h>
#include <symengine/rational.h>
#include <symengine/simplify.h>
#include <symengine/subs.h>

#include &lt;algorithm&gt;
#include &lt;cctype&gt;
#include &lt;cmath&gt;
#include &lt;regex&gt;
#include &lt;set&gt;

namespace calc {

namespace {

enum class TipoToken {
    Numero,
    Identificador,
    Mas,
    Menos,
    Por,
    Div,
    Pot,
    Fact,
    ParIzq,
    ParDer,
    Coma,
    Barra,
    Fin
};

struct Token {
    TipoToken tipo;
    https://www.google.com/search?q=std::string lexema;
};

const std::sethttps://www.google.com/search?q=std::string& funcionesConocidas() {
    static const std::sethttps://www.google.com/search?q=std::string f = {
        "sin", "sen", "cos", "tan", "tg", "cot", "ctg", "sec", "csc",
        "asin", "arcsen", "asen", "acos", "arccos", "atan", "arctan", "arctg",
        "sinh", "senh", "cosh", "tanh", "tgh", "asinh", "acosh", "atanh",
        "sqrt", "raiz", "cbrt", "exp", "ln", "log", "log10", "log2", "logb",
        "abs", "Abs", "sign", "signo", "floor", "piso", "ceil", "ceiling", "techo",
        "mod", "gamma", "erf", "erfc", "Heaviside"
    };
    return f;
}

const std::sethttps://www.google.com/search?q=std::string& constantesConocidas() {
    static const std::sethttps://www.google.com/search?q=std::string c = {
        "e", "E", "i", "I", "pi", "oo", "inf", "infinito"
    };
    return c;
}

https://www.google.com/search?q=std::string reemplazarTodo(https://www.google.com/search?q=std::string s, const https://www.google.com/search?q=std::string& de, const https://www.google.com/search?q=std::string& a) {
    size_t pos = 0;
    while ((pos = s.find(de, pos)) != https://www.google.com/search?q=std::string::npos) {
        s.replace(pos, de.size(), a);
        pos += a.size();
    }
    return s;
}

https://www.google.com/search?q=std::string recortar(const https://www.google.com/search?q=std::string& s) {
    size_t ini = s.find_first_not_of(" \t\r\n");
    if (ini == https://www.google.com/search?q=std::string::npos) return "";
    size_t fin = s.find_last_not_of(" \t\r\n");
    return s.substr(ini, fin - ini + 1);
}

ExprPtr decimalARacional(const https://www.google.com/search?q=std::string& lexema) {
    https://www.google.com/search?q=std::string s = lexema;
    long long exp10 = 0;
    auto posE = s.find_first_of("eE");
    if (posE != https://www.google.com/search?q=std::string::npos) {
        exp10 = std::stoll(s.substr(posE + 1));
        s = s.substr(0, posE);
    }
    auto posPunto = s.find('.');
    if (posPunto != https://www.google.com/search?q=std::string::npos) {
        exp10 -= static_cast&lt;long long&gt;(s.size() - posPunto - 1);
        s.erase(posPunto, 1);
    }
    if (s.empty()) s = "0";
    SymEngine::integer_class num(s);
    SymEngine::integer_class den(1);
    if (exp10 > 0) {
        for (long long i = 0; i < exp10; ++i) num *= 10;
    } else if (exp10 < 0) {
        for (long long i = 0; i < -exp10; ++i) den *= 10;
    }
    return https://www.google.com/search?q=SymEngine::Rational::from_two_ints(num, den);
}

std::vector&lt;Token&gt; tokenizar(const https://www.google.com/search?q=std::string& entrada,
                             bool dividirSimbolos,
                             const std::map<https://www.google.com/search?q=std::string, ExprPtr>& varsUsuario) {
    std::vector&lt;Token&gt; tokens;
    size_t i = 0;
    const size_t n = entrada.size();

    while (i < n) {
        unsigned char c = static_cast<unsigned char>(entrada[i]);
        if (std::isspace(c)) {
            ++i;
            continue;
        }
        if (std::isdigit(c) || (c == '.' && i + 1 < n && std::isdigit(static_cast<unsigned char>(entrada[i + 1])))) {
            size_t ini = i;
            bool tienePunto = false;
            while (i < n) {
                unsigned char ch = static_cast<unsigned char>(entrada[i]);
                if (std::isdigit(ch)) {
                    ++i;
                } else if (ch == '.' && !tienePunto) {
                    tienePunto = true;
                    ++i;
                } else if ((ch == 'e' || ch == 'E') && i + 1 < n &&
                           (std::isdigit(static_cast<unsigned char>(entrada[i + 1])) ||
                            entrada[i + 1] == '+' || entrada[i + 1] == '-')) {
                    ++i;
                    if (i < n && (entrada[i] == '+' || entrada[i] == '-')) ++i;
                } else {
                    break;
                }
            }
            tokens.push_back({TipoToken::Numero, entrada.substr(ini, i - ini)});
            continue;
        }
        if (std::isalpha(c) || c == '_') {
            size_t ini = i;
            while (i < n && (std::isalnum(static_cast<unsigned char>(entrada[i])) || entrada[i] == '_')) {
                ++i;
            }
            std::string ident = entrada.substr(ini, i - ini);
            bool seguidoParentesis = (i < n && entrada[i] == '(');
            bool esConocido = funcionesConocidas().count(ident) ||
                              constantesConocidas().count(ident) ||
                              varsUsuario.count(ident);
            if (dividirSimbolos && !esConocido && ident.size() > 1 &&
                ident.find('_') == std::string::npos && !seguidoParentesis) {
                for (char letra : ident) {
                    tokens.push_back({TipoToken::Identificador, std::string(1, letra)});
                }
            } else {
                tokens.push_back({TipoToken::Identificador, ident});
            }
            continue;
        }
        switch (entrada[i]) {
            case '+': tokens.push_back({TipoToken::Mas, "+"}); ++i; break;
            case '-': tokens.push_back({TipoToken::Menos, "-"}); ++i; break;
            case '*':
                if (i + 1 < n && entrada[i + 1] == '*') {
                    tokens.push_back({TipoToken::Pot, "^"});
                    i += 2;
                } else {
                    tokens.push_back({TipoToken::Por, "*"});
                    ++i;
                }
                break;
            case '/': tokens.push_back({TipoToken::Div, "/"}); ++i; break;
            case '^': tokens.push_back({TipoToken::Pot, "^"}); ++i; break;
            case '!': tokens.push_back({TipoToken::Fact, "!"}); ++i; break;
            case '(': case '[': tokens.push_back({TipoToken::ParIzq, "("}); ++i; break;
            case ')': case ']': tokens.push_back({TipoToken::ParDer, ")"}); ++i; break;
            case ',': tokens.push_back({TipoToken::Coma, ","}); ++i; break;
            case '|': tokens.push_back({TipoToken::Barra, "|"}); ++i; break;
            default:
                throw ErrorSintaxis(
                    std::string("Carácter no permitido: «") + entrada[i] + "».",
                    "Use letras, números y los operadores + - * / ^ ( ) , !");
        }
    }
    tokens.push_back({TipoToken::Fin, ""});
    return tokens;
}

class ParserPratt {
public:
    ParserPratt(std::vector&lt;Token&gt; tokens, const std::map<https://www.google.com/search?q=std::string, ExprPtr>& varsUsuario)
        : tokens_(std::move(tokens)), vars_(varsUsuario) {}

    ExprPtr parsearTodo() {
        auto res = parsearExpresion(0);
        if (actual().tipo != TipoToken::Fin) {
            throw ErrorSintaxis("Símbolo inesperado cerca de «" + actual().lexema + "».");
        }
        return res;
    }

private:
    std::vector&lt;Token&gt; tokens_;
    const std::map<https://www.google.com/search?q=std::string, ExprPtr>& vars_;
    size_t pos_ = 0;

    const Token& actual() const { return tokens_[pos_]; }
    const Token& avanzar() { return tokens_[pos_++]; }

    bool puedeIniciarAtomo(TipoToken t) const {
        return t == TipoToken::Numero || t == TipoToken::Identificador ||
               t == TipoToken::ParIzq;
    }

    int precedencia(TipoToken t) const {
        switch (t) {
            case TipoToken::Mas:
            case TipoToken::Menos: return 10;
            case TipoToken::Por:
            case TipoToken::Div:   return 20;
            case TipoToken::Pot:   return 40;
            case TipoToken::Fact:  return 50;
            default:               return 0;
        }
    }

    ExprPtr construirFuncion(const std::string& nombre, const std::vector<ExprPtr>& args) const {
        using namespace SymEngine;
        auto exigirArgs = [&](size_t esperados) {
            if (args.size() != esperados) {
                throw ErrorSintaxis("La función «" + nombre + "» requiere " +
                                    std::to_string(esperados) + " argumento(s).");
            }
        };

        if (nombre == "sin" || nombre == "sen") { exigirArgs(1); return sin(args[0]); }
        if (nombre == "cos") { exigirArgs(1); return cos(args[0]); }
        if (nombre == "tan" || nombre == "tg") { exigirArgs(1); return tan(args[0]); }
        if (nombre == "cot" || nombre == "ctg") { exigirArgs(1); return cot(args[0]); }
        if (nombre == "sec") { exigirArgs(1); return sec(args[0]); }
        if (nombre == "csc") { exigirArgs(1); return csc(args[0]); }
        if (nombre == "asin" || nombre == "arcsen" || nombre == "asen") { exigirArgs(1); return asin(args[0]); }
        if (nombre == "acos" || nombre == "arccos") { exigirArgs(1); return acos(args[0]); }
        if (nombre == "atan" || nombre == "arctan" || nombre == "arctg") { exigirArgs(1); return atan(args[0]); }
        if (nombre == "sinh" || nombre == "senh") { exigirArgs(1); return sinh(args[0]); }
        if (nombre == "cosh") { exigirArgs(1); return cosh(args[0]); }
        if (nombre == "tanh" || nombre == "tgh") { exigirArgs(1); return tanh(args[0]); }
        if (nombre == "asinh") { exigirArgs(1); return asinh(args[0]); }
        if (nombre == "acosh") { exigirArgs(1); return acosh(args[0]); }
        if (nombre == "atanh") { exigirArgs(1); return atanh(args[0]); }
        if (nombre == "sqrt" || nombre == "raiz") { exigirArgs(1); return sqrt(args[0]); }
        if (nombre == "cbrt") { exigirArgs(1); return cbrt(args[0]); }
        if (nombre == "exp") { exigirArgs(1); return exp(args[0]); }
        if (nombre == "ln") { exigirArgs(1); return log(args[0]); }
        if (nombre == "log") {
            if (args.size() == 1) return log(args[0]);
            if (args.size() == 2) return div(log(args[0]), log(args[1]));
            throw ErrorSintaxis("log() admite 1 o 2 argumentos.");
        }
        if (nombre == "log10") { exigirArgs(1); return div(log(args[0]), log(integer(10))); }
        if (nombre == "log2") { exigirArgs(1); return div(log(args[0]), log(integer(2))); }
        if (nombre == "logb") { exigirArgs(2); return div(log(args[0]), log(args[1])); }
        if (nombre == "abs" || nombre == "Abs") { exigirArgs(1); return abs(args[0]); }
        if (nombre == "sign" || nombre == "signo") { exigirArgs(1); return sign(args[0]); }
        if (nombre == "floor" || nombre == "piso") { exigirArgs(1); return floor(args[0]); }
        if (nombre == "ceil" || nombre == "ceiling" || nombre == "techo") { exigirArgs(1); return ceiling(args[0]); }
        if (nombre == "gamma") { exigirArgs(1); return gamma(args[0]); }
        if (nombre == "erf") { exigirArgs(1); return erf(args[0]); }
        if (nombre == "erfc") { exigirArgs(1); return erfc(args[0]); }
        if (nombre == "Heaviside") { exigirArgs(1); return heaviside(args[0]); }
        if (nombre == "mod") {
            exigirArgs(2);
            return sub(args[0], mul(args[1], floor(div(args[0], args[1]))));
        }
        throw ErrorSintaxis("Función desconocida: «" + nombre + "».");
    }

    ExprPtr parsearPrimario() {
        const Token tok = actual();

        if (tok.tipo == TipoToken::Mas) {
            avanzar();
            return parsearExpresion(30);
        }
        if (tok.tipo == TipoToken::Menos) {
            avanzar();
            return SymEngine::mul(SymEngine::integer(-1), parsearExpresion(30));
        }
        if (tok.tipo == TipoToken::Numero) {
            avanzar();
            return decimalARacional(tok.lexema);
        }
        if (tok.tipo == TipoToken::ParIzq) {
            avanzar();
            auto e = parsearExpresion(0);
            if (actual().tipo != TipoToken::ParDer) {
                throw ErrorSintaxis("Falta paréntesis de cierre ')'.");
            }
            avanzar();
            return e;
        }
        if (tok.tipo == TipoToken::Barra) {
            avanzar();
            auto e = parsearExpresion(0);
            if (actual().tipo != TipoToken::Barra) {
                throw ErrorSintaxis("Falta barra de cierre '|' en valor absoluto.");
            }
            avanzar();
            return SymEngine::abs(e);
        }
        if (tok.tipo == TipoToken::Identificador) {
            avanzar();
            const std::string& id = tok.lexema;

            if (actual().tipo == TipoToken::ParIzq && funcionesConocidas().count(id)) {
                avanzar();
                std::vector<ExprPtr> args;
                if (actual().tipo != TipoToken::ParDer) {
                    while (true) {
                        args.push_back(parsearExpresion(0));
                        if (actual().tipo == TipoToken::Coma) {
                            avanzar();
                        } else {
                            break;
                        }
                    }
                }
                if (actual().tipo != TipoToken::ParDer) {
                    throw ErrorSintaxis("Falta ')' tras los argumentos de «" + id + "».");
                }
                avanzar();
                return construirFuncion(id, args);
            }

            if (funcionesConocidas().count(id)) {
                throw ErrorSintaxis("«" + id + "» es el nombre de una función; indique su argumento entre paréntesis.");
            }

            if (id == "e" || id == "E") return SymEngine::E;
            if (id == "i" || id == "I") return SymEngine::I;
            if (id == "pi") return SymEngine::pi;
            if (id == "oo" || id == "inf" || id == "infinito") return SymEngine::Inf;

            auto it = vars_.find(id);
            if (it != vars_.end()) return it->second;

            return SymEngine::symbol(id);
        }

        throw ErrorSintaxis("Se esperaba una expresión cerca de «" + tok.lexema + "».");
    }

    ExprPtr parsearExpresion(int minPrec) {
        ExprPtr izq = parsearPrimario();

        while (true) {
            TipoToken t = actual().tipo;

            if (t == TipoToken::Fact) {
                if (50 < minPrec) break;
                avanzar();
                if (SymEngine::is_a<SymEngine::Integer>(*izq)) {
                    auto n = SymEngine::rcp_static_cast<const SymEngine::Integer>(izq)->as_int();
                    if (n < 0) throw ErrorDominio("El factorial no está definido para enteros negativos.");
                    izq = SymEngine::factorial(static_cast<unsigned long>(n));
                } else {
                    izq = SymEngine::gamma(SymEngine::add(izq, SymEngine::one));
                }
                continue;
            }

            if (puedeIniciarAtomo(t)) {
                if (20 < minPrec) break;
                ExprPtr der = parsearExpresion(20);
                izq = SymEngine::mul(izq, der);
                continue;
            }

            int prec = precedencia(t);
            if (prec == 0 || prec < minPrec) break;

            avanzar();
            int sigMinPrec = (t == TipoToken::Pot) ? prec : (prec + 1);
            ExprPtr der = parsearExpresion(sigMinPrec);

            switch (t) {
                case TipoToken::Mas:   izq = SymEngine::add(izq, der); break;
                case TipoToken::Menos: izq = SymEngine::sub(izq, der); break;
                case TipoToken::Por:   izq = SymEngine::mul(izq, der); break;
                case TipoToken::Div:
                    if (SymEngine::eq(*der, *SymEngine::zero)) {
                        throw ErrorDominio("División por cero.");
                    }
                    izq = SymEngine::div(izq, der);
                    break;
                case TipoToken::Pot:   izq = SymEngine::pow(izq, der); break;
                default: break;
            }
        }
        return izq;
    }
};

}  // namespace

Analizador::Analizador(const Configuracion& config) : config_(config) {}

void Analizador::definir(const https://www.google.com/search?q=std::string& nombre, const ExprPtr& valor) {
    variables_[nombre] = valor;
}

https://www.google.com/search?q=std::string Analizador::normalizar(const https://www.google.com/search?q=std::string& texto) {
    https://www.google.com/search?q=std::string t = recortar(texto);
    t = reemplazarTodo(t, "×", "*");
    t = reemplazarTodo(t, "·", "*");
    t = reemplazarTodo(t, "÷", "/");
    t = reemplazarTodo(t, "−", "-");
    t = reemplazarTodo(t, "–", "-");
    t = reemplazarTodo(t, "√", " sqrt ");
    t = reemplazarTodo(t, "π", "pi");
    t = reemplazarTodo(t, "∞", "oo");
    t = reemplazarTodo(t, "°", "*pi/180");
    t = reemplazarTodo(t, "²", "^2");
    t = reemplazarTodo(t, "³", "^3");
    t = reemplazarTodo(t, "≤", "<=");
    t = reemplazarTodo(t, "≥", ">=");
    t = reemplazarTodo(t, "≠", "!=");

    std::string compacto;
    bool prevEspacio = false;
    for (char c : t) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            if (!prevEspacio) {
                compacto.push_back(' ');
                prevEspacio = true;
            }
        } else {
            compacto.push_back(c);
            prevEspacio = false;
        }
    }
    return recortar(compacto);
}

ExprPtr Analizador::analizarLado(const https://www.google.com/search?q=std::string& texto) const {
    https://www.google.com/search?q=std::string t = recortar(texto);
    if (t.empty()) {
        throw ErrorSintaxis("Falta una expresión (entrada vacía o lado de la relación vacío).");
    }
    static const std::regex prohibidos(
        R"(__|\b(?:import|exec|eval|compile|open|globals|locals|getattr|setattr|delattr|input)\b)");
    if (std::regex_search(t, prohibidos)) {
        throw ErrorSintaxis("La entrada contiene palabras reservadas no permitidas.");
    }
    auto tokens = tokenizar(t, config_.dividirSimbolos, variables_);
    ParserPratt parser(std::move(tokens), variables_);
    return parser.parsearTodo();
}

ExprPtr Analizador::analizar(const https://www.google.com/search?q=std::string& texto) const {
    https://www.google.com/search?q=std::string t = normalizar(texto);
    if (t.empty()) {
        throw ErrorSintaxis("La entrada está vacía.");
    }

    std::vector<std::string> lados;
    std::vector<std::string> ops;
    size_t inicio = 0;
    int prof = 0;
    for (size_t i = 0; i < t.size(); ++i) {
        if (t[i] == '(' || t[i] == '[') ++prof;
        else if (t[i] == ')' || t[i] == ']') --prof;

        if (prof == 0) {
            std::string op;
            if (i + 1 < t.size()) {
                std::string dos = t.substr(i, 2);
                if (dos == "<=" || dos == ">=" || dos == "!=" || dos == "==") {
                    op = dos;
                }
            }
            if (op.empty() && (t[i] == '=' || t[i] == '<' || t[i] == '>')) {
                op = std::string(1, t[i]);
            }
            if (!op.empty()) {
                lados.push_back(t.substr(inicio, i - inicio));
                ops.push_back(op);
                i += op.size() - 1;
                inicio = i + 1;
            }
        }
    }
    lados.push_back(t.substr(inicio));

    if (ops.empty()) {
        return analizarLado(t);
    }

    std::vector<ExprPtr> exprLados;
    exprLados.reserve(lados.size());
    for (const auto& l : lados) {
        exprLados.push_back(analizarLado(l));
    }

    SymEngine::vec_boolean rels;
    for (size_t k = 0; k < ops.size(); ++k) {
        const auto& op = ops[k];
        const auto& a = exprLados[k];
        const auto& b = exprLados[k + 1];
        if (op == "=" || op == "==") rels.push_back(SymEngine::Eq(a, b));
        else if (op == "!=") rels.push_back(SymEngine::Ne(a, b));
        else if (op == "<") rels.push_back(SymEngine::Lt(a, b));
        else if (op == "<=") rels.push_back(SymEngine::Le(a, b));
        else if (op == ">") rels.push_back(SymEngine::Gt(a, b));
        else if (op == ">=") rels.push_back(SymEngine::Ge(a, b));
    }
    return rels.size() == 1 ? ExprPtr(rels[0]) : ExprPtr(SymEngine::logical_and(rels));
}

ExprPtr Analizador::expresion(const https://www.google.com/search?q=std::string& texto) const {
    auto obj = analizar(texto);
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Relational(*obj) ||
        SymEngine::is_ahttps://www.google.com/search?q=SymEngine::And(*obj)) {
        throw ErrorSintaxis("Se esperaba una expresión, no una ecuación ni una desigualdad.");
    }
    return obj;
}

SymEngine::RCP&lt;const SymEngine::Symbol&gt; Analizador::simbolo(const https://www.google.com/search?q=std::string& texto) const {
    https://www.google.com/search?q=std::string t = recortar(texto);
    static const std::regex valido(R"([A-Za-z_][A-Za-z0-9_]*)");
    if (!std::regex_match(t, valido)) {
        throw ErrorSintaxis("«" + t + "» no es un nombre de variable válido.");
    }
    return SymEngine::symbol(t);
}

std::vectorhttps://www.google.com/search?q=std::string Analizador::dividirNivelSuperior(const https://www.google.com/search?q=std::string& texto,
                                                          const https://www.google.com/search?q=std::string& separadores) {
    std::vectorhttps://www.google.com/search?q=std::string partes;
    https://www.google.com/search?q=std::string actual;
    int prof = 0;
    for (char ch : texto) {
        if (ch == '(' || ch == '[' || ch == '{') ++prof;
        else if (ch == ')' || ch == ']' || ch == '}') {
            --prof;
            if (prof < 0) throw ErrorSintaxis("Paréntesis desbalanceados.");
        }
        if (prof == 0 && separadores.find(ch) != https://www.google.com/search?q=std::string::npos) {
            https://www.google.com/search?q=std::string r = recortar(actual);
            if (!r.empty()) partes.push_back(r);
            actual.clear();
        } else {
            actual.push_back(ch);
        }
    }
    if (prof != 0) throw ErrorSintaxis("Paréntesis desbalanceados.");
    https://www.google.com/search?q=std::string r = recortar(actual);
    if (!r.empty()) partes.push_back(r);
    return partes;
}

ExprPtr Analizador::comoEcuacion(const ExprPtr& objeto) {
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Equality(*objeto)) {
        return objeto;
    }
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::BooleanAtom(*objeto)) {
        throw ErrorDominio("La igualdad no contiene incógnitas (es trivialmente verdadera o falsa).");
    }
    if (SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Relational(*objeto) ||
        SymEngine::is_ahttps://www.google.com/search?q=SymEngine::And(*objeto)) {
        throw ErrorDominio("Se esperaba una ecuación (use el signo =).");
    }
    return SymEngine::Eq(objeto, SymEngine::zero);
}

ValorConvertido Analizador::convertir(TipoParametro tipo, const https://www.google.com/search?q=std::string& texto) const {
    https://www.google.com/search?q=std::string t = recortar(texto);
    switch (tipo) {
        case TipoParametro::Texto:
            return t;
        case TipoParametro::Expr:
            return expresion(t);
        case TipoParametro::Ecuacion:
            return analizar(t);
        case TipoParametro::Sistema: {
            auto conPuntoComa = reemplazarTodo(t, "\n", ";");
            auto partes = dividirNivelSuperior(conPuntoComa, ";");
            if (partes.empty()) {
                throw ErrorSintaxis("Ingrese al menos una ecuación (sepárelas con ;).");
            }
            std::vector&lt;ExprPtr&gt; eqs;
            for (const auto& p : partes) eqs.push_back(analizar(p));
            return eqs;
        }
        case TipoParametro::Simbolo:
            return simbolo(t);
        case TipoParametro::Simbolos: {
            std::vector<SymEngine::RCP&lt;const SymEngine::Symbol&gt;> syms;
            if (!t.empty()) {
                for (const auto& p : dividirNivelSuperior(t, ",")) syms.push_back(simbolo(p));
            }
            return syms;
        }
        case TipoParametro::Entero: {
            auto val = SymEngine::simplify(expresion(t));
            if (!SymEngine::is_ahttps://www.google.com/search?q=SymEngine::Integer(*val)) {
                throw ErrorEntrada("«" + t + "» no es un número entero.");
            }
            return static_cast&lt;int&gt;(
                SymEngine::rcp_static_cast&lt;const https://www.google.com/search?q=SymEngine::Integer&gt;(val)->as_int());
        }
        case TipoParametro::Booleano: {
            https://www.google.com/search?q=std::string low = t;
            std::transform(low.begin(), low.end(), low.begin(),
                           [](unsigned char c) { return static_cast&lt;char&gt;(std::tolower(c)); });
            return low == "s" || low == "si" || low == "sí" ||
                   low == "y" || low == "yes" || low == "true" || low == "1" || low == "v";
        }
        case TipoParametro::Sustituciones: {
            std::map<SymEngine::RCP&lt;const SymEngine::Symbol&gt;, ExprPtr, SymEngine::RCPBasicKeyLess> mapa;
            for (const auto& item : dividirNivelSuperior(t, ",;")) {
                auto pos = item.find('=');
                if (pos == https://www.google.com/search?q=std::string::npos) {
                    throw ErrorSintaxis("Sustitución inválida «" + item + "».", "Use el formato x=2, y=3");
                }
                auto s = simbolo(item.substr(0, pos));
                auto e = expresion(item.substr(pos + 1));
                mapa[s] = e;
            }
            return mapa;
        }
    }
    throw ErrorSintaxis("Tipo de parámetro desconocido.");
}

}  // namespace calc
