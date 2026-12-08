#pragma once

#include "calc/core/ModuloBase.hpp"

namespace calc {

class ModuloCalculo : public ModuloBase {
public:
    using ModuloBase::ModuloBase;

    [[nodiscard]] std::string nombre() const override { return "Cálculo"; }
    [[nodiscard]] std::string descripcion() const override {
        return "Derivadas, integrales, límites, series de Taylor y Fourier, "
               "sumatorias, Laplace y Fourier";
    }
    [[nodiscard]] std::vector<Operacion> operaciones() override;

    Resultado derivada(const ExprPtr& expr,
                       const SymEngine::RCP<const SymEngine::Symbol>& variable, int orden);
    Resultado derivadaParcial(const ExprPtr& expr,
                              const std::vector<SymEngine::RCP<const SymEngine::Symbol>>& variables);
    Resultado integralIndefinida(const ExprPtr& expr,
                                 const SymEngine::RCP<const SymEngine::Symbol>& variable);
    Resultado integralDefinida(const ExprPtr& expr,
                               const SymEngine::RCP<const SymEngine::Symbol>& variable,
                               const ExprPtr& a, const ExprPtr& b);
    Resultado limite(const ExprPtr& expr,
                     const SymEngine::RCP<const SymEngine::Symbol>& variable,
                     const ExprPtr& punto, const std::string& direccion);
    Resultado serieTaylor(const ExprPtr& expr,
                          const SymEngine::RCP<const SymEngine::Symbol>& variable,
                          const ExprPtr& punto, int orden);
    Resultado laplace(const ExprPtr& expr,
                      const SymEngine::RCP<const SymEngine::Symbol>& t,
                      const SymEngine::RCP<const SymEngine::Symbol>& s);
    Resultado laplaceInversa(const ExprPtr& expr,
                             const SymEngine::RCP<const SymEngine::Symbol>& s,
                             const SymEngine::RCP<const SymEngine::Symbol>& t);
    Resultado fourier(const ExprPtr& expr,
                      const SymEngine::RCP<const SymEngine::Symbol>& x,
                      const SymEngine::RCP<const SymEngine::Symbol>& k);
    Resultado fourierInversa(const ExprPtr& expr,
                             const SymEngine::RCP<const SymEngine::Symbol>& k,
                             const SymEngine::RCP<const SymEngine::Symbol>& x);
    Resultado serieFourier(const ExprPtr& expr,
                           const SymEngine::RCP<const SymEngine::Symbol>& variable,
                           const ExprPtr& L, int n);
    Resultado sumatoria(const ExprPtr& expr,
                        const SymEngine::RCP<const SymEngine::Symbol>& variable,
                        const ExprPtr& a, const ExprPtr& b);
    Resultado productoria(const ExprPtr& expr,
                          const SymEngine::RCP<const SymEngine::Symbol>& variable,
                          const ExprPtr& a, const ExprPtr& b);
};

}  // namespace calc
