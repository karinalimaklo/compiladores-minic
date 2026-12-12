#pragma once
#include <string>
#include <vector>
#include "tac.hpp"
#include <unordered_map>
#include "../parser/ast.hpp"

struct Campo {
    std::string nome;
    DataType tipo;
};



class ProgramaTAC {
private:
    std::vector<TAC> funcoes;
    std::unordered_map<std::string, size_t> indice_funcoes;
    std::unordered_map<std::string, std::vector<Campo>> classes;
    std::string funcao_entrada;

public:
    bool adicionar_funcao(TAC&& funcao);
    bool registrar_classe(const std::string& nome, const std::vector<Campo>& campos);
    void definir_entrada (const std::string& nome);

    const std::vector<TAC>& get_funcoes() const;
    const TAC* buscar_funcao(const std::string& nome) const;
    const std::vector<Campo>* buscar_classe(const std::string& nome) const;
    const std::unordered_map<std::string, std::vector<Campo>>& get_classes() const;
    const std::string& get_entrada() const;
};