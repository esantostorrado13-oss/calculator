#include "calc/math/UtilidadesNumericas.hpp"
#include "calc/core/Excepciones.hpp"

#include <Eigen/Dense>
#include <boost/math/quadrature/gauss_kronrod.hpp>
#include <boost/math/quadrature/tanh_sinh.hpp>
#include <symengine/constants.h>
#include <symengine/eval_double.h>
#include <symengine/subs.h>

#include &lt;algorithm&gt;
#include &lt;cmath&gt;
#include &lt;limits&gt;
#include &lt;random&gt;

namespace calc {

std::complex&lt;double&gt; evaluarComplejoEn(
    const ExprPtr& expr,
    const std::vector<std::pair<SymEngine::RCP&lt;const SymEngine::Symbol&gt;, std::complex&lt;double&gt;>>& vals) {
    SymEngine::map_basic_basic mapa;
    for (const auto& [sym, val] : vals) {
        if (std::abs(val.imag()) < 1e-14) {
            mapa[sym] = SymEngine::real_double(val.real());
        } else {
            mapa[sym] = SymEngine::complex_double(val);
        }
    }
    auto sub = SymEngine::subs(expr, mapa);
    return SymEngine::eval_complex_double(*sub);
}

namespace {

double metodoBrent(const std::function<double(double)>& f, double a, double b,
                   double tol = 1e-13, int maxIter = 100) {
    double fa = f(a);
    double fb = f(b);
    if (fa * fb > 0.0) throw std::runtime_error("Brent requiere cambio de signo.");
    if (std::abs(fa) < std::abs(fb)) {
        std::swap(a, b);
        std::swap(fa, fb);
    }
    double c = a, fc = fa, s = b, d = b - a;
    bool mflag = true;
    for (int iter = 0; iter < maxIter; ++iter) {
        if (std::abs(fb) < tol || std::abs(b - a) < tol) return b;
        if (fa != fc && fb != fc) {
            s = a * fb * fc / ((fa - fb) * (fa - fc)) +
                b * fa * fc / ((fb - fa) * (fb - fc)) +
                c * fa * fb / ((fc - fa) * (fc - fb));
        } else {
            s = b - fb * (b - a) / (fb - fa);
        }
        double tmp2 = (3.0 * a + b) / 4.0;
        bool cond1 = !((s > std::min(tmp2, b)) && (s < std::max(tmp2, b)));
        bool cond2 = mflag && (std::abs(s - b) >= std::abs(b - c) / 2.0);
        bool cond3 = !mflag && (std::abs(s - b) >= std::abs(c - d) / 2.0);
        bool cond4 = mflag && (std::abs(b - c) < tol);
        bool cond5 = !mflag && (std::abs(c - d) < tol);
        if (cond1 || cond2 || cond3 || cond4 || cond5) {
            s = (a + b) / 2.0;
            mflag = true;
        } else {
            mflag = false;
        }
        double fs = f(s);
        d = c;
        c = b;
        fc = fb;
        if (fa * fs < 0.0) {
            b = s;
            fb = fs;
        } else {
            a = s;
            fa = fs;
        }
        if (std::abs(fa) < std::abs(fb)) {
            std::swap(a, b);
            std::swap(fa, fb);
        }
    }
    return b;
}

}  // namespace

std::vector&lt;double&gt; raicesRealesNumericas(const ExprPtr& expr,
                                          const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable,
                                          double a, double b, int puntos) {
    auto g = [&](double x) -> double {
        try {
            auto z = evaluarComplejoEn(expr, {{variable, std::complex&lt;double&gt;(x, 0.0)}});
            if (std::abs(z.imag()) > 1e-8 * (1.0 + std::abs(z.real()))) {
                return std::numeric_limits&lt;double&gt;::quiet_NaN();
            }
            return z.real();
        } catch (...) {
            return std::numeric_limits&lt;double&gt;::quiet_NaN();
        }
    };

    double paso = (b - a) / (puntos - 1);
    std::vector<double> xs(puntos), ys(puntos);
    for (int k = 0; k < puntos; ++k) {
        xs[k] = a + k * paso;
        ys[k] = g(xs[k]);
    }

    std::vector<double> candidatas;
    for (int k = 0; k < puntos - 1; ++k) {
        double y0 = ys[k], y1 = ys[k + 1];
        if (!std::isfinite(y0) || !std::isfinite(y1)) continue;
        if (y0 == 0.0) {
            candidatas.push_back(xs[k]);
        } else if (y0 * y1 < 0.0) {
            try {
                double r = metodoBrent(g, xs[k], xs[k + 1]);
                double gr = g(r);
                if (std::isfinite(gr) && std::abs(gr) < 1e-6) {
                    candidatas.push_back(r);
                }
            } catch (...) {
            }
        }
    }
    if (std::isfinite(ys.back()) && ys.back() == 0.0) candidatas.push_back(xs.back());

    std::sort(candidatas.begin(), candidatas.end());
    std::vector<double> unicas;
    for (double r : candidatas) {
        if (unicas.empty() || std::abs(r - unicas.back()) > 1e-8) {
            unicas.push_back(r);
        }
    }
    return unicas;
}

std::vectorstd::complex\&lt;double\&gt; raicesPolinomioEigen(
    const std::vectorstd::complex\&lt;double\&gt;& coefsMayorAMenor) {
    if (coefsMayorAMenor.size() <= 1) return {};
    int n = static_cast&lt;int&gt;(coefsMayorAMenor.size()) - 1;
    std::complex&lt;double&gt; an = coefsMayorAMenor[0];
    if (std::abs(an) < 1e-15) return {};

    Eigen::MatrixXcd comp = Eigen::MatrixXcd::Zero(n, n);
    for (int i = 1; i < n; ++i) comp(i, i - 1) = 1.0;
    for (int j = 0; j < n; ++j) {
        comp(0, j) = -coefsMayorAMenor[j + 1] / an;
    }

    Eigen::ComplexEigenSolver<Eigen::MatrixXcd> solver(comp, false);
    std::vector<std::complex<double>> res;
    res.reserve(n);
    for (int i = 0; i < n; ++i) {
        auto z = solver.eigenvalues()[i];
        if (std::abs(z.real()) < 1e-12) z.real(0.0);
        if (std::abs(z.imag()) < 1e-12) z.imag(0.0);
        res.push_back(z);
    }
    return res;
}

std::vectorstd::vector\&lt;double\&gt; resolverSistemaNumerico(
    const std::vector&lt;ExprPtr&gt;& exprs,
    const std::vector<SymEngine::RCP&lt;const SymEngine::Symbol&gt;>& variables,
    int intentos, double rango, unsigned int semilla) {
    const size_t m = exprs.size();
    const size_t n = variables.size();

    auto evaluarF = [&](const Eigen::VectorXd& x) -> Eigen::VectorXd {
        std::vector<std::pair<SymEngine::RCP<const SymEngine::Symbol>, std::complex<double>>> vals;
        vals.reserve(n);
        for (size_t j = 0; j < n; ++j) vals.emplace_back(variables[j], std::complex<double>(x[j], 0.0));
        Eigen::VectorXd f(m);
        for (size_t i = 0; i < m; ++i) {
            auto z = evaluarComplejoEn(exprs[i], vals);
            if (!std::isfinite(z.real()) || std::abs(z.imag()) > 1e-7) {
                f[i] = 1e12;
            } else {
                f[i] = z.real();
            }
        }
        return f;
    };

    auto jacobiano = [&](const Eigen::VectorXd& x, const Eigen::VectorXd& fx) -> Eigen::MatrixXd {
        Eigen::MatrixXd J(m, n);
        for (size_t j = 0; j < n; ++j) {
            double h = 1e-7 * std::max(1.0, std::abs(x[j]));
            Eigen::VectorXd xh = x;
            xh[j] += h;
            J.col(j) = (evaluarF(xh) - fx) / h;
        }
        return J;
    };

    std::mt19937 rng(semilla);
    std::uniform_real_distribution<double> dist(-rango, rango);
    std::vector<Eigen::VectorXd> soluciones;

    for (int k = 0; k < intentos; ++k) {
        Eigen::VectorXd x(n);
        for (size_t j = 0; j < n; ++j) x[j] = dist(rng);

        double lambda = 1e-3;
        bool exito = false;
        for (int iter = 0; iter < 80; ++iter) {
            Eigen::VectorXd fx = evaluarF(x);
            double norma = fx.lpNorm<Eigen::Infinity>();
            if (norma < 1e-10) {
                exito = true;
                break;
            }
            Eigen::MatrixXd J = jacobiano(x, fx);
            Eigen::MatrixXd A = J.transpose() * J + lambda * Eigen::MatrixXd::Identity(n, n);
            Eigen::VectorXd b = -J.transpose() * fx;
            Eigen::VectorXd dx = A.colPivHouseholderQr().solve(b);
            if (!dx.allFinite()) break;

            Eigen::VectorXd xNuevo = x + dx;
            Eigen::VectorXd fNuevo = evaluarF(xNuevo);
            if (fNuevo.squaredNorm() < fx.squaredNorm()) {
                x = xNuevo;
                lambda = std::max(lambda * 0.3, 1e-12);
                if (dx.norm() < 1e-12 && fNuevo.lpNorm<Eigen::Infinity>() < 1e-9) {
                    exito = true;
                    break;
                }
            } else {
                lambda = std::min(lambda * 5.0, 1e8);
            }
        }

        if (exito && evaluarF(x).lpNorm<Eigen::Infinity>() < 1e-8) {
            bool repetida = false;
            for (const auto& s : soluciones) {
                if ((x - s).norm() < 1e-5) {
                    repetida = true;
                    break;
                }
            }
            if (!repetida) soluciones.push_back(x);
        }
    }

    std::vector<std::vector<double>> out;
    for (const auto& s : soluciones) {
        std::vector<double> fila(n);
        for (size_t j = 0; j < n; ++j) fila[j] = std::abs(s[j]) < 1e-12 ? 0.0 : s[j];
        out.push_back(std::move(fila));
    }
    return out;
}

double integrarNumericamente(const ExprPtr& expr,
                             const SymEngine::RCP&lt;const SymEngine::Symbol&gt;& variable,
                             const ExprPtr& a, const ExprPtr& b) {
    bool infA = SymEngine::eq(*a, *SymEngine::NegInf);
    bool infB = SymEngine::eq(*b, *SymEngine::Inf);
    bool infPosA = SymEngine::eq(*a, *SymEngine::Inf);
    bool infNegB = SymEngine::eq(*b, *SymEngine::NegInf);

    auto f = [&](double x) -> double {
        auto z = evaluarComplejoEn(expr, {{variable, std::complex<double>(x, 0.0)}});
        if (std::abs(z.imag()) > 1e-8 * (1.0 + std::abs(z.real()))) {
            throw ErrorDominio("El integrando toma valores complejos en el intervalo real.");
        }
        return z.real();
    };

    if (infPosA || infNegB) {
        throw ErrorDominio("Límites de integración impropia inválidos.");
    }

    using GK61 = boost::math::quadrature::gauss_kronrod<double, 61>;
    double error = 0.0;

    if (infA && infB) {
        auto g = [&](double t) {
            double c = std::cos(t);
            double x = std::tan(t);
            return f(x) / (c * c);
        };
        constexpr double halfPi = 1.57079632679489661923;
        return GK61::integrate(g, -halfPi + 1e-12, halfPi - 1e-12, 8, 1e-10, &error);
    }
    if (infB) {
        double da = SymEngine::eval_double(*a);
        auto g = [&](double t) {
            double d = 1.0 - t;
            return f(da + t / d) / (d * d);
        };
        return GK61::integrate(g, 0.0, 1.0 - 1e-12, 8, 1e-10, &error);
    }
    if (infA) {
        double db = SymEngine::eval_double(*b);
        auto g = [&](double t) {
            double d = 1.0 + t;
            return f(db + t / d) / (d * d);
        };
        return GK61::integrate(g, -1.0 + 1e-12, 0.0, 8, 1e-10, &error);
    }

    double da = SymEngine::eval_double(*a);
    double db = SymEngine::eval_double(*b);
    return GK61::integrate(f, da, db, 8, 1e-10, &error);
}

}  // namespace calc
