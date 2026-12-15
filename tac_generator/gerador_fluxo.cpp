#include "gerador_fluxo.hpp"

#include <algorithm>
#include <set>
#include <stdexcept>
#include <unordered_map>

GeradorFluxo::GeradorFluxo(const TAC& tac) {
    gerar_blocos(tac);
    gerar_arestas(tac);
}

TipoFluxo GeradorFluxo::verificarDesvio(const quadruple& quad) const {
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
        case Operation::Delete:
            return TipoFluxo::SemDesvio;
    }

    throw std::runtime_error("Grafo de fluxo: operacao TAC desconhecida.");
}

void GeradorFluxo::gerar_blocos(const TAC& tac) {
    const auto& codigo = tac.ler_quadrupla();
    if (codigo.empty()) return;

    std::set<int> lideres{0};

    for (size_t i = 0; i < codigo.size(); ++i) {
        const quadruple& q = codigo[i];

        if (q.op == Operation::Label)
            lideres.insert(static_cast<int>(i));

        const TipoFluxo fluxo = verificarDesvio(q);
        if ((fluxo == TipoFluxo::DesvioCondicional ||
             fluxo == TipoFluxo::DesvioIncondicional ||
             fluxo == TipoFluxo::Retorno) &&
            i + 1 < codigo.size()) {
            lideres.insert(static_cast<int>(i + 1));
        }
    }

    std::vector<int> inicio(lideres.begin(), lideres.end());

    for (size_t i = 0; i < inicio.size(); ++i) {
        Bloco bloco;
        bloco.inicio = inicio[i];
        bloco.fim = (i + 1 < inicio.size())
            ? inicio[i + 1] - 1
            : static_cast<int>(codigo.size()) - 1;

        const int indice = static_cast<int>(blocos.size());
        blocos.push_back(std::move(bloco));

        for (int instrucao = inicio[i]; instrucao <= blocos.back().fim; ++instrucao) {
            if (codigo[static_cast<size_t>(instrucao)].op == Operation::Label) {
                const Operand& rotulo = codigo[static_cast<size_t>(instrucao)].result;
                if (rotulo.type != OpType::Label ||
                    !std::holds_alternative<std::string>(rotulo.value)) {
                    throw std::runtime_error("Grafo de fluxo: instrucao LABEL invalida.");
                }

                const std::string& nome = std::get<std::string>(rotulo.value);
                if (!rotulo_bloco.emplace(nome, indice).second)
                    throw std::runtime_error("Grafo de fluxo: rotulo duplicado '" + nome + "'.");
            }
        }
    }
}

void GeradorFluxo::gerar_arestas(const TAC& tac) {
    const auto& codigo = tac.ler_quadrupla();

    auto adicionarAresta = [this](int origem, int destino) {
        if (origem < 0 || destino < 0 ||
            origem >= static_cast<int>(blocos.size()) ||
            destino >= static_cast<int>(blocos.size())) {
            return;
        }

        auto& sucessores = blocos[static_cast<size_t>(origem)].sucessores;
        if (std::find(sucessores.begin(), sucessores.end(), destino) != sucessores.end())
            return;

        sucessores.push_back(destino);
        blocos[static_cast<size_t>(destino)].predecessores.push_back(origem);
    };

    for (size_t i = 0; i < blocos.size(); ++i) {
        const Bloco& bloco = blocos[i];
        const quadruple& ultima = codigo[static_cast<size_t>(bloco.fim)];
        const TipoFluxo fluxo = verificarDesvio(ultima);
        const int proximo = (i + 1 < blocos.size()) ? static_cast<int>(i + 1) : -1;

        if (fluxo == TipoFluxo::DesvioCondicional ||
            fluxo == TipoFluxo::DesvioIncondicional) {
            if (ultima.result.type != OpType::Label ||
                !std::holds_alternative<std::string>(ultima.result.value)) {
                throw std::runtime_error("Grafo de fluxo: destino de desvio invalido.");
            }

            const std::string& nome = std::get<std::string>(ultima.result.value);
            auto destino = rotulo_bloco.find(nome);
            if (destino == rotulo_bloco.end())
                throw std::runtime_error("Grafo de fluxo: rotulo inexistente '" + nome + "'.");

            adicionarAresta(static_cast<int>(i), destino->second);

            if (fluxo == TipoFluxo::DesvioCondicional)
                adicionarAresta(static_cast<int>(i), proximo);
        } else if (fluxo != TipoFluxo::Retorno) {
            adicionarAresta(static_cast<int>(i), proximo);
        }
    }
}

const std::vector<Bloco>& GeradorFluxo::get_blocos() const {
    return blocos;
}
