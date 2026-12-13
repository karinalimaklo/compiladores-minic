
#pragma once
#include "program_tac.hpp"

#include <iosfwd>
#include <string>

//Retorna o programa TAC em formato textual
std::string imprimirProgramaTAC(
    const ProgramaTAC& programa
);

//Escreve o TAC em um fluxo de saida
void imprimirProgramaTAC(
    const ProgramaTAC& programa,
    std::ostream& saida
);
