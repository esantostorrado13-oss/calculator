#pragma once

#include "calc/core/ModuloBase.hpp"

namespace calc {

class ModuloAlgebra : public ModuloBase {
public:
    using ModuloBase::ModuloBase;

    [[nodiscard]] std::string nombre() const override { return "Álgebra y aritmética"; }
    [[nodiscard]] std::string descripcion() const override {
        return "Evaluar, simplificar, factorizar, ecuaciones, sistemas, "
               "desigualdades, trigonometría y números complejos";
    }
    [[nodiscard]] std::vector<Operacion> operaciones() override;

    Resultado evaluar(const ExprPtr& expr);
    Resultado sustituir(const ExprPtr& expr,
                        const std::map<SymEngine::RCP<const SymEngine::Symbol>, ExprPtr,
                                       SymEngine::RCPBasicKeyLess>& valores);
    Resultado simplificar(const ExprPtr& expr);
    Resultado expandir(const ExprPtr& expr);
    Resultado factorizar(const ExprPtr& expr, bool gaussiana);
    Resultado fraccionesParciales(const ExprPtr& expr,
                                  const SymEngine::RCP<const SymEngine::Symbol>& variable);
    Resultado resolverEcuacion(const ExprPtr& ecuacion,
                               const SymEngine::RCP<const SymEngine::Symbol>& variable);
    Resultado resolverSistema(const std::vector<ExprPtr>& sistema,
                              std::vector<SymEngine::RCP<const SymEngine::Symbol>> variables);
    Resultado desigualdad(const ExprPtr& desig,
                          const SymEngine::RCP<const SymEngine::Symbol>& variable);
    Resultado simplificarTrig(const ExprPtr& expr);
    Resultado expandirTrig(const ExprPtr& expr);
    Resultado reescribir(const ExprPtr& expr, const std::string& forma);
    Resultado formasComplejas(const ExprPtr& expr);
    Resultado raicesComplejas(const ExprPtr& expr, int n);
};

}  // namespace calc
