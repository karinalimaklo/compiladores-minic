
#pragma once
#include "../tac_generator/tac.hpp"
#include "../tac_generator/program_tac.hpp"
#include "tac_value.hpp"
#include <unordered_map>
#include <vector>
#include <string>
#include <memory>

class TacInterpreter {
private:

    struct Frame {
        const TAC* funcao = nullptr;
        //Memória local da função
        std::unordered_map<std::string, std::shared_ptr<TacCell>> memoria;
        //Argumentos recebidos pelas instruções Param
        std::vector<TacValue> parametrosPendentes;
    };
    const ProgramaTAC* programaAtual = nullptr;
    //Executa uma função específica
    TacValue executarFuncao(const std::string& nome, const std::vector<TacValue>& argumentos);

    //Lê o valor de um operando
    TacValue lerOperando(const Operand& operando, Frame& frame);

    //Obtém a célula associada a uma variável ou temporário
    std::shared_ptr<TacCell> obterCelula(const Operand& operando, Frame& frame);

    //Escreve um valor em uma variável ou temporário
    void escreverOperando(const Operand& destino, const TacValue& valor, Frame& frame);

    //Obtém um ponteiro válido
    std::shared_ptr<TacCell> obterPonteiro(const TacValue& valor);

    //Obtém um objeto a partir de seu endereço
    std::shared_ptr<TacObject> obterObjeto(const TacValue& valor);

    //Cria valores padrão de acordo com o tipo
    TacValue criarValorPadrao(const DataType& tipo);

    //Avalia uma condição lógica
    bool converterParaBool(const TacValue& valor);

    //Compara dois valores
    bool comparar(Operation operacao, const TacValue& esquerda, const TacValue& direita);

    //Conversões numéricas
    int converterParaInt(const TacValue& valor);
    double converterParaDouble(const TacValue& valor);

    //Extrai o nome de um operando textual
    std::string obterNome(const Operand& operando);
public:
    TacInterpreter() = default;
    //Executa a função de entrada do programa
    TacValue executar(const ProgramaTAC& programa);
};
