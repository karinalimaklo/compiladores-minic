#include "gerador_fluxo.hpp"
#include <vector>
#include <unordered_map>
#include <iostream>
#include <sstream>

GeradorFluxo:: GeradorFluxo(const TAC& tac) {
    this->gerar_blocos(tac);
    this->gerar_arestas(tac);
    this->imprimir_grafo(tac);
}
TipoFluxo GeradorFluxo::verificarDesvio(const quadruple& quad) {
    switch (quad.op) {
        case Operation::Goto:
            return TipoFluxo::DesvioIncondicional;
        case Operation::IfLt:
        case Operation::IfLe:
        case Operation::IfGt:
        case Operation::IfGe:
        case Operation::IfEq:
        case Operation::IfNe:
        case Operation::IfFalse:
            return TipoFluxo::DesvioCondicional;
        case Operation::Return:
            return TipoFluxo::Retorno;
        case Operation::AddInt:
        case Operation::SubInt:
        case Operation::MulInt:
        case Operation::DivInt:
        case Operation::Mod:
        case Operation::AddDouble:
        case Operation::SubDouble:
        case Operation::MulDouble:
        case Operation::DivDouble:
        case Operation::Min:
        case Operation::Not:
        case Operation::Copy:
        case Operation::Label:
        case Operation::Param:
        case Operation::Call:
        case Operation::AddrOf:
        case Operation::Load:
        case Operation::Store:
        case Operation::FieldLoad:
        case Operation::FieldStore:
        case Operation::New:
            return TipoFluxo::SemDesvio;
    }
    throw std::runtime_error("Erro interno do grafo de fluxo: operacao desconhecida.");
}
void GeradorFluxo:: gerar_blocos(const TAC& tac) {
    const std::vector<quadruple>& quadruplas_temp = tac.ler_quadrupla();
    this->blocos.push_back({0,0});
    for (auto & quadrupla : quadruplas_temp) {
        TipoFluxo fluxo = verificarDesvio(quadrupla);
        if(((contador_inst+1) < quadruplas_temp.size()) && (quadruplas_temp.at(contador_inst+1).op == Operation::Label)) {
            this->blocos.at(contador_bloco).fim = contador_inst++;
            contador_bloco++;
            const std::string nome = std::get<std::string>(quadruplas_temp.at(contador_inst).result.value);
            this->blocos.push_back({contador_inst});
            this->rotulo_bloco[nome] = contador_bloco;

        } else if (fluxo==TipoFluxo::DesvioCondicional || 
        (fluxo == TipoFluxo::Retorno && (contador_inst+1) < quadruplas_temp.size() ||
        fluxo==TipoFluxo::DesvioIncondicional)){
            this->blocos.at(contador_bloco).fim = contador_inst++;
            this->blocos.push_back({contador_inst});
            this->contador_bloco++;       
        } else {
            contador_inst++;
        }
    }  
    this->blocos.at(contador_bloco).fim = contador_inst-1; 
}
void GeradorFluxo::gerar_arestas(const TAC& tac) {
    const std::vector<quadruple>& quadruplas_temp = tac.ler_quadrupla();

    for (int i = 0; i < this->blocos.size(); i++) {
        const quadruple& quad_atual = quadruplas_temp.at(blocos.at(i).fim);
        if(verificarDesvio(quad_atual)==TipoFluxo::DesvioCondicional) {
            const std::string& nome = std::get<std::string>(quad_atual.result.value);
            int indice_dest = this->rotulo_bloco[nome];
            blocos.at(i).sucessores.push_back(indice_dest);
            blocos.at(i).sucessores.push_back(i+1);
            blocos.at(indice_dest).predecessores.push_back(i);
            blocos.at(i+1).predecessores.push_back(i);
        } else if(verificarDesvio(quad_atual)==TipoFluxo::DesvioIncondicional) {
            const std::string& nome = std::get<std::string>(quad_atual.result.value);
            int indice_dest = this->rotulo_bloco[nome];
            blocos.at(i).sucessores.push_back(indice_dest);
            blocos.at(indice_dest).predecessores.push_back(i);
        } else if (verificarDesvio(quad_atual)==TipoFluxo::SemDesvio) {
            blocos.at(i).sucessores.push_back(i+1);
            blocos.at(i+1).predecessores.push_back(i);
        }
    } 
}
void GeradorFluxo::imprimir_grafo(const TAC& tac) const {
    const std::vector<quadruple>& quadruplas = tac.ler_quadrupla();

    //Converte um operando em texto
    auto texto = [](const Operand& o) -> std::string {
        switch (o.type) {
            case OpType::NoOp:        return "";
            case OpType::Nullptr:     return "nullptr";
            case OpType::IntConst:    return std::to_string(std::get<int>(o.value));
            case OpType::BoolConst:   return std::get<bool>(o.value) ? "true" : "false";
            case OpType::CharConst:   return std::string("'") + std::get<char>(o.value) + "'";
            case OpType::DoubleConst: {
                std::ostringstream ss;
                ss << std::get<double>(o.value);
                return ss.str();
            }
            case OpType::Var:
            case OpType::Temp:
            case OpType::Label:
            case OpType::Fun:
            case OpType::Field:
            case OpType::Class:
                return std::get<std::string>(o.value);
        }
        return "?";
    };

    //Converte uma quadrupla em uma linha de TAC legivel
    auto linha = [&texto](const quadruple& q) -> std::string {
        std::string a = texto(q.operand1), b = texto(q.operand2), r = texto(q.result);
        switch (q.op) {
            case Operation::AddInt:    case Operation::AddDouble: return r + " = " + a + " + " + b;
            case Operation::SubInt:    case Operation::SubDouble: return r + " = " + a + " - " + b;
            case Operation::MulInt:    case Operation::MulDouble: return r + " = " + a + " * " + b;
            case Operation::DivInt:    case Operation::DivDouble: return r + " = " + a + " / " + b;
            case Operation::Mod:        return r + " = " + a + " % " + b;
            case Operation::Min:        return r + " = -" + a;
            case Operation::Not:        return r + " = !" + a;
            case Operation::Copy:       return r + " = " + a;
            case Operation::Goto:       return "goto " + r;
            case Operation::IfLt:       return "if " + a + " < " + b + " goto " + r;
            case Operation::IfLe:       return "if " + a + " <= " + b + " goto " + r;
            case Operation::IfGt:       return "if " + a + " > " + b + " goto " + r;
            case Operation::IfGe:       return "if " + a + " >= " + b + " goto " + r;
            case Operation::IfEq:       return "if " + a + " == " + b + " goto " + r;
            case Operation::IfNe:       return "if " + a + " != " + b + " goto " + r;
            case Operation::IfFalse:    return "ifFalse " + a + " goto " + r;
            case Operation::Label:      return r + ":";
            case Operation::Param:      return "param " + a;
            case Operation::Call:       return (r.empty() ? "" : r + " = ") + "call " + a + ", " + b;
            case Operation::Return:     return a.empty() ? "return" : "return " + a;
            case Operation::AddrOf:     return r + " = &" + a;
            case Operation::Load:       return r + " = *" + a;
            case Operation::Store:      return "*" + r + " = " + a;
            case Operation::FieldLoad:  return r + " = " + a + "->" + b;
            case Operation::FieldStore: return r + "->" + b + " = " + a;
            case Operation::New:        return r + " = new" + (a.empty() ? "" : " " + a);
        }
        return "?";
    };

    //Converte uma lista de indices de blocos em texto (ex: "B1 B3")
    auto lista = [](const std::vector<int>& indices) -> std::string {
        if (indices.empty()) {
            return "-";
        }
        std::string s;
        for (int k = 0; k < indices.size(); ++k) {
            if (k > 0) s += " ";
            s += "B" + std::to_string(indices[k]);
        }
        return s;
    };

    std::cout << "Grafo de fluxo: " << tac.ler_nome_funcao() << "\n";
    for (int i = 0; i < blocos.size(); ++i) {
        const Bloco& bloco = blocos[i];
        std::cout << "B" << i << " [" << bloco.inicio << "-" << bloco.fim << "]"
                  << "  pred: " << lista(bloco.predecessores)
                  << "  suc: " << lista(bloco.sucessores) << "\n";
        for (int j = bloco.inicio; j <= bloco.fim && j < quadruplas.size(); ++j) {
            std::cout << "    " << j << ": " << linha(quadruplas[j]) << "\n";
        }
    }
    std::cout << "\n";
}