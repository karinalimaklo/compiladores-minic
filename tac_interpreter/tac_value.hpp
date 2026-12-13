
#pragma once
#include <variant>
#include <string>
#include <memory>
#include <unordered_map>
#include <stdexcept>

struct TacObject;
struct TacCell;

//Valor utilizado durante a execução do TAC
using TacValue = std::variant<
    std::monostate, //Representa nullptr e ausência de valor
    int,
    double,
    char,
    bool,
    std::shared_ptr<TacCell>, //Representa célula de memória e ponteiros
    std::shared_ptr<TacObject> //Representa objetos
>;

//Célula de memória utilizada para variáveis e ponteiros
struct TacCell {
    TacValue valor;
    bool alocadaComNew = false;
    bool liberada = false;
};

//Representação de uma instância de classe
struct TacObject {
    std::string nomeClasse;
    std::unordered_map<std::string, std::shared_ptr<TacCell>> campos;
};

//Exceção específica do interpretador de TAC
class TacRuntimeException : public std::runtime_error {
public:
    explicit TacRuntimeException(const std::string& mensagem): std::runtime_error(mensagem) {}
};
