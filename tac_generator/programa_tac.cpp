#include <utility>
#include "program_tac.hpp"

bool ProgramaTAC::adicionar_funcao(TAC&& funcao) {
    const std::string nome = funcao.ler_nome_funcao(); //copia: a funcao sera movida logo abaixo

    if (indice_funcoes.find(nome) != indice_funcoes.end()) {
        return false;
    }

    size_t posicao = funcoes.size();
    funcoes.push_back(std::move(funcao));
    indice_funcoes.emplace(nome, posicao);
    return true;
}

bool ProgramaTAC::registrar_classe(const std::string& nome, const std::vector<Campo>& campos) {
    auto [it, inserido] = classes.emplace(nome, campos);
    return inserido;
}

void ProgramaTAC::definir_entrada(const std::string& nome) {
    funcao_entrada = nome;
}

const std::vector<TAC>& ProgramaTAC::get_funcoes() const {
    return funcoes;
}

const TAC* ProgramaTAC::buscar_funcao(const std::string& nome) const {
    auto it = indice_funcoes.find(nome);
    if (it == indice_funcoes.end()) {
        return nullptr;
    }
    return &funcoes[it->second];
}

const std::vector<Campo>* ProgramaTAC::buscar_classe(const std::string& nome) const {
    auto it = classes.find(nome);
    if (it == classes.end()) {
        return nullptr;
    }
    return &(it->second);
}

const std::unordered_map<std::string, std::vector<Campo>>& ProgramaTAC::get_classes() const {
    return classes;
}

const std::string& ProgramaTAC::get_entrada() const {
    return funcao_entrada;
}