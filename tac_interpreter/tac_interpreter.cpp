#include "tac_interpreter.hpp"
#include <iostream>
#include <cmath>
#include <utility>
#include <algorithm>

//Conversões

int TacInterpreter::converterParaInt(const TacValue& valor) {

    if (std::holds_alternative<int>(valor)) {
        return std::get<int>(valor);
    }

    if (std::holds_alternative<double>(valor)) {
        return static_cast<int>(std::get<double>(valor));
    }

    if (std::holds_alternative<char>(valor)) {
        return static_cast<int>(std::get<char>(valor));
    }

    if (std::holds_alternative<bool>(valor)) {
        return std::get<bool>(valor) ? 1 : 0;
    }

    throw TacRuntimeException("Conversao para int invalida.");
}

double TacInterpreter::converterParaDouble(const TacValue& valor) {

    if (std::holds_alternative<double>(valor)) {
        return std::get<double>(valor);
    }

    if (std::holds_alternative<int>(valor)) {
        return static_cast<double>(std::get<int>(valor));
    }

    throw TacRuntimeException("Conversao para double invalida.");
}

bool TacInterpreter::converterParaBool(const TacValue& valor) {

    if (std::holds_alternative<bool>(valor)) {
        return std::get<bool>(valor);
    }

    if (std::holds_alternative<int>(valor)) {
        return std::get<int>(valor) != 0;
    }

    if (std::holds_alternative<double>(valor)) {
        return std::get<double>(valor) != 0.0;
    }

    if (std::holds_alternative<char>(valor)) {
        return std::get<char>(valor) != '\0';
    }

    if (std::holds_alternative<std::monostate>(valor)) {
        return false;
    }

    if (std::holds_alternative<std::shared_ptr<TacCell>>(valor)) {
        return static_cast<bool>(std::get<std::shared_ptr<TacCell>>(valor));
    }

    if (std::holds_alternative<std::shared_ptr<TacObject>>(valor)) {
        return static_cast<bool>(std::get<std::shared_ptr<TacObject>>(valor));
    }

    return false;
}

//Memória
std::shared_ptr<TacCell> TacInterpreter::obterCelula(const Operand& operando, Frame& frame) {

    if (operando.type != OpType::Var && operando.type != OpType::Temp) {
        throw TacRuntimeException("Operando nao representa uma variavel ou temporario.");
    }
    std::string nome = obterNome(operando);
    auto it = frame.memoria.find(nome);

    if (it == frame.memoria.end()) {
        throw TacRuntimeException("Variavel ou temporario inexistente: " + nome);
    }

    if (!it->second || it->second->liberada) {
        throw TacRuntimeException("Acesso a uma celula de memoria invalida: " + nome);
    }

    return it->second;
}

void TacInterpreter::escreverOperando(const Operand& destino, const TacValue& valor, Frame& frame) {
    std::shared_ptr<TacCell> celula = obterCelula(destino, frame);
    celula->valor = valor;
}

std::shared_ptr<TacCell> TacInterpreter::obterPonteiro(const TacValue& valor) {

    if (!std::holds_alternative<std::shared_ptr<TacCell>>(valor)) {
        throw TacRuntimeException("Tentativa de utilizar um valor que nao e ponteiro.");
    }

    auto ponteiro = std::get<std::shared_ptr<TacCell>>(valor);

    if (!ponteiro || ponteiro->liberada) {
        throw TacRuntimeException("Tentativa de acessar um ponteiro nulo ou invalido.");
    }

    return ponteiro;
}

std::shared_ptr<TacObject> TacInterpreter::obterObjeto(const TacValue& valor) {

    TacValue conteudo = valor;

    if (std::holds_alternative<std::shared_ptr<TacCell>>(conteudo)) {
        auto celula = obterPonteiro(conteudo);
        conteudo = celula->valor;
    }

    if (!std::holds_alternative<std::shared_ptr<TacObject>>(conteudo)) {
        throw TacRuntimeException("Endereco nao representa um objeto valido.");
    }

    auto objeto = std::get<std::shared_ptr<TacObject>>(conteudo);

    if (!objeto) {
        throw TacRuntimeException("Tentativa de acessar um objeto nulo.");
    }

    return objeto;
}

TacValue TacInterpreter::criarValorPadrao(const DataType& tipo) {

    if (tipo.pointerLevel > 0) {
        return std::monostate{};
    }

    switch (tipo.kind) {

        case DataTypeKind::Int:
            return 0;

        case DataTypeKind::Double:
            return 0.0;

        case DataTypeKind::Char:
            return '\0';

        case DataTypeKind::Bool:
            return false;

        case DataTypeKind::Void:
            return std::monostate{};

        case DataTypeKind::Pointer:
            return std::monostate{};

        case DataTypeKind::Class:
            return std::monostate{};
    }

    return std::monostate{};
}

// Operandos

std::string TacInterpreter::obterNome(const Operand& operando) {

    if (!std::holds_alternative<std::string>(operando.value)) {
        throw TacRuntimeException("Operando textual invalido.");
    }

    return std::get<std::string>(operando.value);
}

TacValue TacInterpreter::lerOperando(const Operand& operando, Frame& frame) {

    switch (operando.type) {

        case OpType::NoOp:
            return std::monostate{};

        case OpType::Var:
        case OpType::Temp:
            return obterCelula(operando, frame)->valor;

        case OpType::IntConst:
            return std::get<int>(operando.value);

        case OpType::DoubleConst:
            return std::get<double>(operando.value);

        case OpType::CharConst:
            return std::get<char>(operando.value);

        case OpType::BoolConst:
            return std::get<bool>(operando.value);

        case OpType::Nullptr:
            return std::monostate{};

        default:
            throw TacRuntimeException("Tipo de operando nao pode ser avaliado como valor.");
    }
}

//Comparações

bool TacInterpreter::comparar(Operation operacao, const TacValue& esquerda, const TacValue& direita) {

    //Comparacoes numericas
    if ((std::holds_alternative<int>(esquerda) || std::holds_alternative<double>(esquerda)) && (std::holds_alternative<int>(direita) || std::holds_alternative<double>(direita))) {

        double a = converterParaDouble(esquerda);
        double b = converterParaDouble(direita);

        switch (operacao) {
            case Operation::IfLt: return a < b;
            case Operation::IfLe: return a <= b;
            case Operation::IfGt: return a > b;
            case Operation::IfGe: return a >= b;
            case Operation::IfEq: return a == b;
            case Operation::IfNe: return a != b;
            default: break;
        }
    }

    //Comparacoes entre caracteres
    if (std::holds_alternative<char>(esquerda) && std::holds_alternative<char>(direita)) {

        char a = std::get<char>(esquerda);
        char b = std::get<char>(direita);

        switch (operacao) {
            case Operation::IfLt: return a < b;
            case Operation::IfLe: return a <= b;
            case Operation::IfGt: return a > b;
            case Operation::IfGe: return a >= b;
            case Operation::IfEq: return a == b;
            case Operation::IfNe: return a != b;
            default: break;
        }
    }

    //Comparacoes entre valores do mesmo tipo
    if (esquerda.index() == direita.index()) {

        switch (operacao) {

            case Operation::IfEq:
                return esquerda == direita;

            case Operation::IfNe:
                return !(esquerda == direita);

            default:
                break;
        }
    }

    //Comparacao entre nullptr e ponteiros
    if (operacao == Operation::IfEq || operacao == Operation::IfNe) {

        bool iguais = false;

        if (std::holds_alternative<std::monostate>(esquerda) && std::holds_alternative<std::shared_ptr<TacCell>>(direita)) {

            iguais = !std::get<std::shared_ptr<TacCell>>(direita);

        } else if (std::holds_alternative<std::shared_ptr<TacCell>>(esquerda) && std::holds_alternative<std::monostate>(direita)) {

            iguais = !std::get<std::shared_ptr<TacCell>>(esquerda);
        }

        return operacao == Operation::IfEq ? iguais : !iguais;
    }

    throw TacRuntimeException("Comparacao entre tipos incompativeis.");
}

//Execução de uma função
TacValue TacInterpreter::executarFuncao(const std::string& nome, const std::vector<TacValue>& argumentos) {

    const TAC* funcao = programaAtual->buscar_funcao(nome);

    if (!funcao) {
        throw TacRuntimeException("Funcao TAC nao encontrada: " + nome);
    }

    const auto& parametros = funcao->get_parametros();

    if (parametros.size() != argumentos.size()) {
        throw TacRuntimeException("Quantidade incorreta de argumentos na funcao: " + nome);
    }

    Frame frame;
    frame.funcao = funcao;

    //Cria o armazenamento de todos os simbolos
    for (const auto& [nomeSimbolo, simbolo] : funcao->get_tabela()) {

        auto celula = std::make_shared<TacCell>();
        celula->valor = criarValorPadrao(simbolo.tipo);
        frame.memoria.emplace(nomeSimbolo, std::move(celula));
    }

    //Inicializa os parametros da funcao
    for (size_t i = 0; i < parametros.size(); ++i) {

        const std::string& nomeParametro = parametros[i].nome;

        auto it = frame.memoria.find(nomeParametro);

        if (it == frame.memoria.end()) {
            throw TacRuntimeException("Parametro nao encontrado na tabela de simbolos.");
        }

        it->second->valor = argumentos[i];
    }

    //Mapeia os rotulos para os indices das instrucoes
    const auto& instrucoes = funcao->ler_quadrupla();
    std::unordered_map<std::string, size_t> rotulos;

    for (size_t i = 0; i < instrucoes.size(); ++i) {
        if (instrucoes[i].op == Operation::Label) {
            rotulos[obterNome(instrucoes[i].result)] = i;
        }
    }

    size_t pc = 0;

    while (pc < instrucoes.size()) {

        const quadruple& q = instrucoes[pc];
        TacValue a;
        TacValue b;
        switch (q.op) {

            //Aritmética envolvendo inteiros
            case Operation::AddInt:
                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.operand2, frame);
                escreverOperando(q.result, converterParaInt(a) + converterParaInt(b), frame);
                break;

            case Operation::SubInt:
                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.operand2, frame);
                escreverOperando(q.result, converterParaInt(a) - converterParaInt(b), frame);
                break;

            case Operation::MulInt:
                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.operand2, frame);
                escreverOperando(q.result, converterParaInt(a) * converterParaInt(b), frame);
                break;

            case Operation::DivInt:
                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.operand2, frame);
                if (converterParaInt(b) == 0) {
                    throw TacRuntimeException("Divisao inteira por zero.");
                }
                escreverOperando(q.result, converterParaInt(a) / converterParaInt(b), frame);
                break;

            case Operation::Mod:
                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.operand2, frame);
                if (converterParaInt(b) == 0) {
                    throw TacRuntimeException("Modulo por zero.");
                }
                escreverOperando(q.result, converterParaInt(a) % converterParaInt(b), frame);
                break;

            //Aritmética double
            case Operation::AddDouble:
                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.operand2, frame);
                escreverOperando(q.result, converterParaDouble(a) + converterParaDouble(b), frame);
                break;

            case Operation::SubDouble:
                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.operand2, frame);
                escreverOperando(q.result, converterParaDouble(a) - converterParaDouble(b), frame);
                break;

            case Operation::MulDouble:
                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.operand2, frame);
                escreverOperando(q.result, converterParaDouble(a) * converterParaDouble(b), frame);
                break;

            case Operation::DivDouble:
                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.operand2, frame);

                if (converterParaDouble(b) == 0.0) {
                    throw TacRuntimeException("Divisao double por zero.");
                }
                escreverOperando(q.result, converterParaDouble(a) / converterParaDouble(b), frame);
                break;

            //Operações unárias
            case Operation::Min:
                a = lerOperando(q.operand1, frame);
                if (std::holds_alternative<double>(a)) {
                    escreverOperando(q.result, -std::get<double>(a), frame);
                } else {
                    escreverOperando(q.result, -converterParaInt(a), frame);
                }
                break;

            case Operation::Not:
                a = lerOperando(q.operand1, frame);
                escreverOperando(q.result, !converterParaBool(a), frame);
                break;

            //Atribuição
            case Operation::Copy:
                a = lerOperando(q.operand1, frame);
                escreverOperando(q.result, a, frame);
                break;

            //Desvios
            case Operation::Goto: {

                std::string destino = obterNome(q.result);
                auto it = rotulos.find(destino);
                if (it == rotulos.end()) {
                    throw TacRuntimeException("Rotulo inexistente: " + destino);
                }
                pc = it->second + 1;
                continue;
            }

            case Operation::IfLt:
            case Operation::IfLe:
            case Operation::IfGt:
            case Operation::IfGe:
            case Operation::IfEq:
            case Operation::IfNe: {

                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.operand2, frame);

                if (comparar(q.op, a, b)) {

                    std::string destino = obterNome(q.result);
                    auto it = rotulos.find(destino);

                    if (it == rotulos.end()) {
                        throw TacRuntimeException("Rotulo inexistente: " + destino);
                    }

                    pc = it->second + 1;
                    continue;
                }

                break;
            }

            case Operation::IfFalse:

                a = lerOperando(q.operand1, frame);
                if (!converterParaBool(a)) {

                    std::string destino = obterNome(q.result);
                    auto it = rotulos.find(destino);

                    if (it == rotulos.end()) {
                        throw TacRuntimeException("Rotulo inexistente: " + destino);
                    }

                    pc = it->second + 1;
                    continue;
                }

                break;

            case Operation::Label:
                break;

            //Parâmetros e chamadas
            case Operation::Param:

                a = lerOperando(q.operand1, frame);
                frame.parametrosPendentes.push_back(a);
                break;

            case Operation::Call: {

                std::string nomeFuncao = obterNome(q.operand1);
                int quantidade = converterParaInt(lerOperando(q.operand2, frame));

                if (quantidade < 0 || static_cast<size_t>(quantidade) > frame.parametrosPendentes.size()) {
                    throw TacRuntimeException("Quantidade invalida de parametros na chamada.");
                }

                std::vector<TacValue> args(frame.parametrosPendentes.end() - quantidade, frame.parametrosPendentes.end());
                frame.parametrosPendentes.erase(frame.parametrosPendentes.end() - quantidade, frame.parametrosPendentes.end());
                TacValue retorno = executarFuncao(nomeFuncao, args);

                if (q.result.type != OpType::NoOp) {
                    escreverOperando(q.result, retorno, frame);
                }

                break;
            }

            case Operation::Return:
                return lerOperando(q.operand1, frame);

            //Ponteiros
            case Operation::AddrOf: {

                auto celula = obterCelula(q.operand1, frame);
                escreverOperando(q.result, celula, frame);

                break;
            }

            case Operation::Load: {

                a = lerOperando(q.operand1, frame);
                auto ponteiro = obterPonteiro(a);
                escreverOperando(q.result, ponteiro->valor, frame);

                break;
            }

            case Operation::Store: {

                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.result, frame);
                auto ponteiro = obterPonteiro(b);
                ponteiro->valor = a;

                break;
            }

            //Objetos e campos
            case Operation::FieldLoad: {

                a = lerOperando(q.operand1, frame);
                auto objeto = obterObjeto(a);
                std::string campo = obterNome(q.operand2);
                auto it = objeto->campos.find(campo);

                if (it == objeto->campos.end()) {
                    throw TacRuntimeException("Campo inexistente: " + campo);
                }

                escreverOperando(q.result, it->second->valor, frame);

                break;
            }

            case Operation::FieldStore: {

                a = lerOperando(q.operand1, frame);
                b = lerOperando(q.result, frame);
                auto objeto = obterObjeto(b);
                std::string campo = obterNome(q.operand2);
                auto it = objeto->campos.find(campo);

                if (it == objeto->campos.end()) {
                    throw TacRuntimeException("Campo inexistente: " + campo);
                }

                it->second->valor = a;

                break;
            }

            //Alocação dinâmica
            case Operation::New: {

                auto alocacao = std::make_shared<TacCell>();
                alocacao->alocadaComNew = true;

                if (q.operand1.type == OpType::Class) {

                    std::string nomeClasse = obterNome(q.operand1);

                    const auto* campos = programaAtual->buscar_classe(nomeClasse);

                    if (!campos) {
                        throw TacRuntimeException("Classe inexistente: " + nomeClasse);
                    }

                    auto objeto = std::make_shared<TacObject>();
                    objeto->nomeClasse = nomeClasse;

                    for (const Campo& campo : *campos) {

                        auto celula = std::make_shared<TacCell>();
                        celula->valor = criarValorPadrao(campo.tipo);
                        objeto->campos.emplace(campo.nome, std::move(celula));
                    }
                    alocacao->valor = objeto;
                } else {
                    alocacao->valor = std::monostate{};
                }
                escreverOperando(q.result, alocacao, frame);
                break;
            }

            case Operation::Delete: {
                 a = lerOperando(q.operand1, frame);

                // delete nullptr é permitido e não faz nada.
                if (std::holds_alternative<std::monostate>(a)) {
                    break;
                }

                if (!std::holds_alternative<std::shared_ptr<TacCell>>(a)) {
                    throw TacRuntimeException("Operacao delete recebeu um valor que nao e ponteiro.");
                }

                auto alocacao = std::get<std::shared_ptr<TacCell>>(a);

                if (!alocacao) {
                    break;
                }

                //Impede liberar enderecos de variaveis locais
                if (!alocacao->alocadaComNew) {
                    throw TacRuntimeException("Delete aplicado a memoria que nao foi alocada com new.");
                }

                //Impede liberar a mesma alocacao duas vezes
                if (alocacao->liberada) {
                    throw TacRuntimeException("Tentativa de desalocar duas vezes a mesma memoria.");
                }

                //Marca a alocacao como liberada
                alocacao->liberada = true;
                //Invalida o conteudo da celula
                alocacao->valor = std::monostate{};

                break;
            }

            default:
                throw TacRuntimeException("Operacao TAC nao implementada.");
        }

        ++pc;
    }

    return std::monostate{};
}


TacValue TacInterpreter::executar(const ProgramaTAC& programa) {
    programaAtual = &programa;
    if (programa.get_entrada().empty()) {
        throw TacRuntimeException("Programa TAC nao possui funcao de entrada.");
    }
    return executarFuncao(programa.get_entrada(), {});
}
