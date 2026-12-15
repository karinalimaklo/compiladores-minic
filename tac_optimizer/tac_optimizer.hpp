#pragma once

#include "available_expressions.hpp"

//Mantém o gerador de TAC independente das otimizacoes
class TacOptimizer {
public:
    ProgramaTAC otimizarAvailableExpressions(const ProgramaTAC& programa) const;
};
