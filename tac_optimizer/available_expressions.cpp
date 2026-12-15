#include "available_expressions.hpp"
#include "../tac_generator/gerador_fluxo.hpp"

#include <algorithm>
#include <deque>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace {

using Conjunto = std::set<std::string>;
using Mapeamento = std::set<std::pair<std::string, std::string>>;

struct Expressao {
    std::string chave;
    std::string texto;
    Operation operacao;
    Operand esquerda;
    Operand direita;
};

struct BlocoInterno {
    int inicio = 0;
    int fim = -1;
    std::vector<int> predecessores;
    std::vector<int> sucessores;
};

struct CFG {
    std::vector<BlocoInterno> blocos;
    std::vector<int> blocoDaInstrucao;
};

bool ehAritmeticaBinaria(Operation op) {
    switch (op) {
        case Operation::AddInt:
        case Operation::SubInt:
        case Operation::MulInt:
        case Operation::DivInt:
        case Operation::Mod:
        case Operation::AddDouble:
        case Operation::SubDouble:
        case Operation::MulDouble:
        case Operation::DivDouble:
            return true;
        default:
            return false;
    }
}

std::string simboloOperacao(Operation op) {
    switch (op) {
        case Operation::AddInt: case Operation::AddDouble: return "+";
        case Operation::SubInt: case Operation::SubDouble: return "-";
        case Operation::MulInt: case Operation::MulDouble: return "*";
        case Operation::DivInt: case Operation::DivDouble: return "/";
        case Operation::Mod: return "%";
        default: return "?";
    }
}

std::string chaveOperando(const Operand& op) {
    std::ostringstream out;
    out << static_cast<int>(op.type) << ':';
    switch (op.type) {
        case OpType::Var:
        case OpType::Temp:
        case OpType::Label:
        case OpType::Fun:
        case OpType::Field:
        case OpType::Class:
            out << std::get<std::string>(op.value);
            break;
        case OpType::IntConst:
            out << std::get<int>(op.value);
            break;
        case OpType::DoubleConst:
            out.precision(17);
            out << std::get<double>(op.value);
            break;
        case OpType::CharConst:
            out << static_cast<int>(std::get<char>(op.value));
            break;
        case OpType::BoolConst:
            out << (std::get<bool>(op.value) ? '1' : '0');
            break;
        case OpType::Nullptr:
        case OpType::NoOp:
            break;
    }
    return out.str();
}

std::string textoOperando(const Operand& op) {
    switch (op.type) {
        case OpType::Var:
        case OpType::Temp:
        case OpType::Label:
        case OpType::Fun:
        case OpType::Field:
        case OpType::Class:
            return std::get<std::string>(op.value);
        case OpType::IntConst: return std::to_string(std::get<int>(op.value));
        case OpType::DoubleConst: {
            std::ostringstream out;
            out.precision(15);
            out << std::get<double>(op.value);
            return out.str();
        }
        default: return "?";
    }
}

bool operandoNumericoValido(const Operand& op, const TAC& funcao, bool doubleOp) {
    if (op.type == OpType::IntConst) return !doubleOp;
    if (op.type == OpType::DoubleConst) return doubleOp;

    if (op.type != OpType::Var && op.type != OpType::Temp) return false;

    const Symbol* simbolo = funcao.ler_simbolo(std::get<std::string>(op.value));
    if (!simbolo || simbolo->end_tomado || simbolo->tipo.pointerLevel != 0) return false;

    if (doubleOp) return simbolo->tipo.kind == DataTypeKind::Double;
    return simbolo->tipo.kind == DataTypeKind::Int;
}

bool obterExpressao(const quadruple& q, const TAC& funcao, Expressao& expressao) {
    if (!ehAritmeticaBinaria(q.op)) return false;
    if (q.result.type != OpType::Var && q.result.type != OpType::Temp) return false;

    const bool doubleOp =
        q.op == Operation::AddDouble || q.op == Operation::SubDouble ||
        q.op == Operation::MulDouble || q.op == Operation::DivDouble;

    if (!operandoNumericoValido(q.operand1, funcao, doubleOp) ||
        !operandoNumericoValido(q.operand2, funcao, doubleOp)) {
        return false;
    }

    Operand a = q.operand1;
    Operand b = q.operand2;
    std::string ka = chaveOperando(a);
    std::string kb = chaveOperando(b);

    const bool comutativa =
        q.op == Operation::AddInt || q.op == Operation::MulInt ||
        q.op == Operation::AddDouble || q.op == Operation::MulDouble;

    if (comutativa && kb < ka) {
        std::swap(a, b);
        std::swap(ka, kb);
    }

    expressao.operacao = q.op;
    expressao.esquerda = a;
    expressao.direita = b;
    expressao.chave = std::to_string(static_cast<int>(q.op)) + "|" + ka + "|" + kb;
    expressao.texto = textoOperando(a) + " " + simboloOperacao(q.op) + " " + textoOperando(b);
    return true;
}

bool obterDestinoEscrito(const quadruple& q, std::string& nome) {
    switch (q.op) {
        case Operation::AddInt: case Operation::SubInt:
        case Operation::MulInt: case Operation::DivInt: case Operation::Mod:
        case Operation::AddDouble: case Operation::SubDouble:
        case Operation::MulDouble: case Operation::DivDouble:
        case Operation::Min: case Operation::Not: case Operation::Copy:
        case Operation::Call: case Operation::AddrOf: case Operation::Load:
        case Operation::FieldLoad: case Operation::New:
            if (q.result.type == OpType::Var || q.result.type == OpType::Temp) {
                nome = std::get<std::string>(q.result.value);
                return true;
            }
            return false;
        default:
            return false;
    }
}

bool contemOperando(const Expressao& expr, const std::string& nome) {
    auto contem = [&nome](const Operand& op) {
        return (op.type == OpType::Var || op.type == OpType::Temp) &&
               std::get<std::string>(op.value) == nome;
    };
    return contem(expr.esquerda) || contem(expr.direita);
}

void invalidarDestino(Mapeamento& estado, const std::string& destino,
                      const std::unordered_map<std::string, Expressao>& expressoes) {
    for (auto it = estado.begin(); it != estado.end();) {
        auto expr = expressoes.find(it->first);
        const bool usaDestino = expr != expressoes.end() && contemOperando(expr->second, destino);
        const bool sobrescreveResultado = it->second == destino;
        if (usaDestino || sobrescreveResultado) it = estado.erase(it);
        else ++it;
    }
}

bool efeitoMemoriaDesconhecido(Operation op) {
    return op == Operation::Call || op == Operation::Store || op == Operation::FieldStore || op == Operation::Delete;
}

void transferirMapeamentoInstrucao(const quadruple& q, const TAC& funcao, Mapeamento& estado, const std::unordered_map<std::string, Expressao>& expressoes)
{
    if (efeitoMemoriaDesconhecido(q.op)) {
        estado.clear();
        return;
    }

    std::string destino;
    const bool escreve = obterDestinoEscrito(q, destino);
    if (escreve) invalidarDestino(estado, destino, expressoes);

    Expressao expr;
    if (obterExpressao(q, funcao, expr) &&
        (q.result.type == OpType::Var || q.result.type == OpType::Temp)) {
        //Um calculo novo acrescenta outro local que contem a expressao
        //Resultados anteriores continuam validos enquanto nao forem escritos
        estado.emplace(expr.chave, std::get<std::string>(q.result.value));
    }
}

CFG construirCFG(const TAC& funcao) {
    GeradorFluxo gerador(funcao);
    const auto& blocosFluxo = gerador.get_blocos();

    CFG cfg;
    cfg.blocos.reserve(blocosFluxo.size());
    cfg.blocoDaInstrucao.assign(funcao.ler_quadrupla().size(), -1);

    for (size_t i = 0; i < blocosFluxo.size(); ++i) {
        BlocoInterno bloco;
        bloco.inicio = blocosFluxo[i].inicio;
        bloco.fim = blocosFluxo[i].fim;
        bloco.predecessores = blocosFluxo[i].predecessores;
        bloco.sucessores = blocosFluxo[i].sucessores;
        cfg.blocos.push_back(std::move(bloco));

        for (int instrucao = blocosFluxo[i].inicio; instrucao <= blocosFluxo[i].fim; ++instrucao) {
            cfg.blocoDaInstrucao[static_cast<size_t>(instrucao)] =
                static_cast<int>(i);
        }
    }

    return cfg;
}

std::vector<bool> alcancaveis(const CFG& cfg) {
    std::vector<bool> alcancavel(cfg.blocos.size(), false);
    if (cfg.blocos.empty()) return alcancavel;

    std::deque<int> fila{0};
    alcancavel[0] = true;
    while (!fila.empty()) {
        int atual = fila.front();
        fila.pop_front();
        for (int s : cfg.blocos[atual].sucessores) {
            if (!alcancavel[s]) {
                alcancavel[s] = true;
                fila.push_back(s);
            }
        }
    }
    return alcancavel;
}

std::string nomeDestinoComoOperando(const TAC& funcao, const std::string& nome) {
    const Symbol* simbolo = funcao.ler_simbolo(nome);
    if (!simbolo) throw std::runtime_error("TAC invalido: simbolo '" + nome + "' nao registrado.");
    return simbolo->tipo_simbolo == SymbolType::Temp ? "T" : "V";
}

Operand criarOperandoResultado(const TAC& funcao, const std::string& nome) {
    return Operand{nomeDestinoComoOperando(funcao, nome) == "T" ? OpType::Temp : OpType::Var, nome};
}

TAC reconstruirFuncao(const TAC& original, const std::vector<quadruple>& codigo) {
    TAC copia(original.ler_nome_funcao());

    for (const auto& parametro : original.get_parametros())
        copia.registrar_param(parametro.nome, parametro.tipo);

    for (const auto& [nome, simbolo] : original.get_tabela()) {
        if (simbolo.tipo_simbolo == SymbolType::Param) continue;
        copia.registrar_simbolo(nome, simbolo.tipo, simbolo.tipo_simbolo);
        if (simbolo.end_tomado) copia.tornar_marcado(nome);
    }

    for (const auto& q : codigo) copia.inserir_quad(q);
    return copia;
}

ResultadoAnaliseAvailableExpressions analisarInterno(const TAC& funcao, std::unordered_map<std::string, Expressao>& expressoesSaida, std::vector<Mapeamento>& entradasMapeamento, std::vector<Mapeamento>& saidasMapeamento){
    ResultadoAnaliseAvailableExpressions resultado;
    CFG cfg = construirCFG(funcao);
    const auto& codigo = funcao.ler_quadrupla();
    const size_t n = cfg.blocos.size();

    std::vector<Conjunto> gen(n), kill(n), in(n), out(n);
    std::set<std::string> universo;

    //Primeiro identifica o universo de expressoes da funcao
    for (const quadruple& q : codigo) {
        Expressao expr;
        if (obterExpressao(q, funcao, expr)) {
            expressoesSaida[expr.chave] = expr;
            universo.insert(expr.chave);
        }
    }

    //Recalcula KILL usando o universo completo 
    for (size_t b = 0; b < n; ++b) {
        kill[b].clear();
        gen[b].clear();
        for (int i = cfg.blocos[b].inicio; i <= cfg.blocos[b].fim; ++i) {
            const quadruple& q = codigo[static_cast<size_t>(i)];
            if (efeitoMemoriaDesconhecido(q.op)) {
                for (const auto& chave : universo) {
                    kill[b].insert(chave);
                    gen[b].erase(chave);
                }
            } else {
                std::string destino;
                if (obterDestinoEscrito(q, destino)) {
                    for (const auto& [chave, expr] : expressoesSaida) {
                        if (contemOperando(expr, destino)) {
                            kill[b].insert(chave);
                            gen[b].erase(chave);
                        }
                    }
                }
            }
            Expressao expr;
            if (obterExpressao(q, funcao, expr)) {
                gen[b].insert(expr.chave);
            }
        }
    }

    const auto alcancavel = alcancaveis(cfg);
    const Conjunto conjuntoUniverso(universo.begin(), universo.end());

    for (size_t b = 0; b < n; ++b) {
        if (b != 0 && alcancavel[b]) in[b] = conjuntoUniverso;
        out[b] = in[b];
    }

    bool mudou = true;
    while (mudou) {
        mudou = false;
        for (size_t b = 0; b < n; ++b) {
            if (!alcancavel[b]) continue;

            Conjunto novoIn;
            if (b != 0) {
                bool primeiroPred = true;
                for (int pred : cfg.blocos[b].predecessores) {
                    if (!alcancavel[pred]) continue;
                    if (primeiroPred) {
                        novoIn = out[pred];
                        primeiroPred = false;
                    } else {
                        Conjunto intersecao;
                        std::set_intersection(novoIn.begin(), novoIn.end(), out[pred].begin(), out[pred].end(), std::inserter(intersecao, intersecao.begin()));
                        novoIn = std::move(intersecao);
                    }
                }
                if (primeiroPred) novoIn.clear();
            }

            Conjunto novoOut;
            for (const auto& e : novoIn)
                if (!kill[b].count(e)) novoOut.insert(e);
            novoOut.insert(gen[b].begin(), gen[b].end());

            if (novoIn != in[b] || novoOut != out[b]) {
                in[b] = std::move(novoIn);
                out[b] = std::move(novoOut);
                mudou = true;
            }
        }
    }

    //Segunda analise must: alem da expressao estar disponivel, exige-se que o mesmo destino que guarda seu valor esteja disponivel em todos os predecessores. Isso permite substituir sem introduzir PHI
    std::set<std::pair<std::string, std::string>> universoPares;
    for (size_t i = 0; i < codigo.size(); ++i) {
        Expressao expr;
        if (obterExpressao(codigo[i], funcao, expr) &&
            (codigo[i].result.type == OpType::Var || codigo[i].result.type == OpType::Temp)) {
            universoPares.emplace(expr.chave, std::get<std::string>(codigo[i].result.value));
        }
    }

    entradasMapeamento.assign(n, {});
    saidasMapeamento.assign(n, {});
    for (size_t b = 0; b < n; ++b) {
        if (b != 0 && alcancavel[b])
            entradasMapeamento[b] = Mapeamento(universoPares.begin(), universoPares.end());
        saidasMapeamento[b] = entradasMapeamento[b];
    }

    mudou = true;
    while (mudou) {
        mudou = false;
        for (size_t b = 0; b < n; ++b) {
            if (!alcancavel[b]) continue;

            Mapeamento novoIn;
            if (b != 0) {
                bool primeiroPred = true;
                for (int pred : cfg.blocos[b].predecessores) {
                    if (!alcancavel[pred]) continue;
                    if (primeiroPred) {
                        novoIn = saidasMapeamento[pred];
                        primeiroPred = false;
                    } else {
                        Mapeamento intersecao;
                        std::set_intersection(novoIn.begin(), novoIn.end(),
                            saidasMapeamento[pred].begin(), saidasMapeamento[pred].end(),
                            std::inserter(intersecao, intersecao.begin()));
                        novoIn = std::move(intersecao);
                    }
                }
                if (primeiroPred) novoIn.clear();
            }

            Mapeamento novoOut = novoIn;
            for (int i = cfg.blocos[b].inicio; i <= cfg.blocos[b].fim; ++i)
                transferirMapeamentoInstrucao(codigo[static_cast<size_t>(i)], funcao, novoOut, expressoesSaida);

            if (novoIn != entradasMapeamento[b] || novoOut != saidasMapeamento[b]) {
                entradasMapeamento[b] = std::move(novoIn);
                saidasMapeamento[b] = std::move(novoOut);
                mudou = true;
            }
        }
    }

    resultado.universo.reserve(universo.size());
    for (const auto& chave : universo) resultado.universo.push_back(expressoesSaida.at(chave).texto);

    resultado.blocos.reserve(n);
    for (size_t b = 0; b < n; ++b) {
        BlocoAvailableExpressions bloco;
        bloco.inicio = cfg.blocos[b].inicio;
        bloco.fim = cfg.blocos[b].fim;
        bloco.predecessores = cfg.blocos[b].predecessores;
        bloco.sucessores = cfg.blocos[b].sucessores;
        for (const auto& e : gen[b]) bloco.gen.push_back(expressoesSaida.at(e).texto);
        for (const auto& e : kill[b]) bloco.kill.push_back(expressoesSaida.at(e).texto);
        for (const auto& e : in[b]) bloco.in.push_back(expressoesSaida.at(e).texto);
        for (const auto& e : out[b]) bloco.out.push_back(expressoesSaida.at(e).texto);
        resultado.blocos.push_back(std::move(bloco));
    }

    return resultado;
}

} // namespace

ResultadoAnaliseAvailableExpressions AvailableExpressions::analisar(const TAC& funcao) const {
    std::unordered_map<std::string, Expressao> expressoes;
    std::vector<Mapeamento> entradas, saidas;
    return analisarInterno(funcao, expressoes, entradas, saidas);
}

ProgramaTAC AvailableExpressions::otimizar(const ProgramaTAC& programa) const {
    ProgramaTAC otimizado;
    for (const auto& [nome, campos] : programa.get_classes())
        otimizado.registrar_classe(nome, campos);

    for (const TAC& funcao : programa.get_funcoes()) {
        std::unordered_map<std::string, Expressao> expressoes;
        std::vector<Mapeamento> entradas, saidas;
        (void)analisarInterno(funcao, expressoes, entradas, saidas);

        CFG cfg = construirCFG(funcao);
        const auto& original = funcao.ler_quadrupla();
        std::vector<quadruple> novoCodigo = original;

        for (size_t b = 0; b < cfg.blocos.size(); ++b) {
            Mapeamento estado = entradas[b];

            for (int i = cfg.blocos[b].inicio; i <= cfg.blocos[b].fim; ++i) {
                quadruple& q = novoCodigo[static_cast<size_t>(i)];

                Expressao expr;
                if (obterExpressao(q, funcao, expr)) {
                    const std::string destino = std::get<std::string>(q.result.value);
                    auto disponivel = estado.lower_bound({expr.chave, ""});
                    while (disponivel != estado.end() &&
                           disponivel->first == expr.chave &&
                           disponivel->second == destino) {
                        ++disponivel;
                    }

                    if (disponivel != estado.end() && disponivel->first == expr.chave) {
                        const std::string fonte = disponivel->second;
                        q = quadruple{
                            Operation::Copy,
                            criarOperandoResultado(funcao, fonte),
                            {},
                            q.result
                        };
                    }
                }

                //A transferencia considera a semantica original: a instrucao substituida por COPY ainda define o mesmo valor da expressao
                transferirMapeamentoInstrucao(original[static_cast<size_t>(i)], funcao, estado, expressoes);
            }
        }

        TAC copia = reconstruirFuncao(funcao, novoCodigo);
        if (!otimizado.adicionar_funcao(std::move(copia)))
            throw std::runtime_error("Erro ao reconstruir funcao TAC otimizada.");
    }

    otimizado.definir_entrada(programa.get_entrada());
    return otimizado;
}
