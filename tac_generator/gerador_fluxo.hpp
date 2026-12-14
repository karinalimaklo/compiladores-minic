#include "tac.hpp"
#include "program_tac.hpp"
#include <vector>
#include <string>
#include <unordered_map>

enum class TipoFluxo {
    DesvioCondicional,
    DesvioIncondicional,
    SemDesvio,
    Retorno
};
struct Bloco {
    int inicio;
    int fim;
    std::vector<int> predecessores;
    std::vector<int> sucessores;
};

class GeradorFluxo {
private:
    std::vector<Bloco> blocos;
    int contador_bloco = 0;
    int contador_inst = 0;
    std::unordered_map<std::string, int> rotulo_bloco;
public:
    GeradorFluxo (const TAC& tac);
    void gerar_blocos(const TAC& tac);
    void gerar_arestas(const TAC& tac);
    TipoFluxo verificarDesvio(const quadruple& quad);


};

