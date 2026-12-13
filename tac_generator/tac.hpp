#pragma once
#include "../parser/ast.hpp"
#include <variant>
#include <memory>
#include <string>
#include <vector>
#include <unordered_map>


enum class Operation {
    AddInt, SubInt, MulInt, DivInt, Mod,
    AddDouble, SubDouble, MulDouble, DivDouble,
    Min, Not,
    Copy,
    Goto, IfLt, IfLe, IfGt, IfGe, IfEq, IfNe, IfFalse,
    Label,
    Param, Call, Return,
    AddrOf, Load, Store,
    FieldLoad, FieldStore, New, Delete
    
}; 
enum class OpType {
    NoOp, Var, Temp, 
    IntConst, DoubleConst,
    CharConst, BoolConst,
    Nullptr, Label, Fun,
    Field, Class
};
enum class SymbolType {
    Param, Local, Temp
};
struct Symbol {
    SymbolType tipo_simbolo;
    DataType tipo;
    bool end_tomado = false;
};
struct Operand {
    OpType type = OpType::NoOp;
    std::variant<std::monostate, std::string, int, double, char, bool> value; 
};

struct Parametro {
    std::string nome;
    DataType tipo;
};

struct quadruple {
    Operation op;
    Operand operand1;
    Operand operand2;
    Operand result;
};

class TAC {
private:
    std::string nome_funcao;
    std::vector<quadruple> quadruplas;
    std::vector<Parametro> parametros;
    std::unordered_map<std::string, Symbol> tabela_simbolos;
public:
    explicit TAC(const std::string& nome) : nome_funcao(nome) {}
    void inserir_quad(const quadruple& quadrupla);
    bool registrar_simbolo(std::string nome, DataType tipo, SymbolType especie);
    bool tornar_marcado(std::string nome);
    bool registrar_param(std::string nome, DataType tipo);
    const std::string& ler_nome_funcao() const;
    const Symbol* ler_simbolo(std::string nome) const;
    const std::vector<quadruple>& ler_quadrupla() const;
    const std::vector<Parametro>& get_parametros() const;
    const std::unordered_map<std::string, Symbol>& get_tabela() const;

};