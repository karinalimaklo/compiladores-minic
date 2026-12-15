#pragma once

#include "../tac_generator/tac.hpp"
#include "../tac_generator/program_tac.hpp"

#include <string>
#include <vector>

struct BlocoAvailableExpressions {
    int inicio = 0;
    int fim = -1;
    std::vector<int> predecessores;
    std::vector<int> sucessores;
    std::vector<std::string> gen;
    std::vector<std::string> kill;
    std::vector<std::string> in;
    std::vector<std::string> out;
};

struct ResultadoAnaliseAvailableExpressions {
    std::vector<std::string> universo;
    std::vector<BlocoAvailableExpressions> blocos;
};

//Analise de fluxo de dados forward, must-analysis, para expressões aritmeticas escalares
//A transformacao substitui recomputacoes por COPY quando existe um temporario/variavel de resultado valido em todos os caminhos de entrada
class AvailableExpressions {
public:
    ResultadoAnaliseAvailableExpressions analisar(const TAC& funcao) const;
    ProgramaTAC otimizar(const ProgramaTAC& programa) const;
};
