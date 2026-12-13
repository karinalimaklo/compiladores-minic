#include "tac.hpp"
#include <vector>
#include <unordered_map>
#include <string>





void TAC:: inserir_quad(const quadruple& quadrupla) {
    this->quadruplas.push_back(quadrupla);
}
bool TAC::registrar_simbolo(std::string nome, DataType tipo, SymbolType especie) {
    auto simbolo = tabela_simbolos.find(nome);
    if (simbolo != tabela_simbolos.end()) {
        return false;
    }
    tabela_simbolos[nome] = Symbol{especie, tipo, false};
    return true;
}
bool TAC::tornar_marcado(std::string nome) {
    auto simbolo = tabela_simbolos.find(nome);
    if(simbolo != tabela_simbolos.end()) {
        tabela_simbolos[nome].end_tomado = true;
        return true;
    } else {
        return false;
    }
}
bool TAC::registrar_param(std::string nome, DataType tipo) {
    auto param = tabela_simbolos.find(nome);
    if(param != tabela_simbolos.end()) {
        return false;
    }
    parametros.push_back(Parametro{nome, tipo});
    tabela_simbolos[nome] = (Symbol{SymbolType::Param, tipo, false});
    return true;

}
const std::string& TAC::ler_nome_funcao() const {
    return nome_funcao;
}
const Symbol* TAC::ler_simbolo(std::string nome) const {
    auto simbolo_lido = tabela_simbolos.find(nome);
    if(simbolo_lido != tabela_simbolos.end()) {
        return &(simbolo_lido->second);
    } else {
        return nullptr;
    }

}
const  std::vector<quadruple>& TAC:: ler_quadrupla() const {
    return quadruplas;
}
const std::vector<Parametro>& TAC:: get_parametros() const {
    return parametros;
}
const std::unordered_map<std::string, Symbol>& TAC:: get_tabela() const {
    return tabela_simbolos;
}