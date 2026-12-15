#include "tac_optimizer.hpp"

ProgramaTAC TacOptimizer::otimizarAvailableExpressions(const ProgramaTAC& programa) const {
    AvailableExpressions availableExpressions;
    return availableExpressions.otimizar(programa);
}
