#pragma once

#include "tac.hpp"

#include <string>
#include <unordered_map>
#include <vector>

enum class TipoFluxo {
    DesvioCondicional,
    DesvioIncondicional,
    SemDesvio,
    Retorno
};

struct Bloco {
    int inicio = 0;
    int fim = -1;
    std::vector<int> predecessores;
    std::vector<int> sucessores;
};

//Construtor do grafo de fluxo de controle de uma funcao TAC
//A classe apenas constroi e disponibiliza o grafo
class GeradorFluxo {
private:
    std::vector<Bloco> blocos;
    std::unordered_map<std::string, int> rotulo_bloco;

    void gerar_blocos(const TAC& tac);
    void gerar_arestas(const TAC& tac);

public:
    explicit GeradorFluxo(const TAC& tac);

    TipoFluxo verificarDesvio(const quadruple& quad) const;
    const std::vector<Bloco>& get_blocos() const;
};
