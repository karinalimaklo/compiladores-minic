#include "tac_printer.hpp"

#include <iomanip>
#include <sstream>
#include <string>
#include <variant>

namespace {

std::string nomeTipo(const DataType& tipo) {
    std::string base;
    switch (tipo.kind) {
        case DataTypeKind::Int: base = "int"; break;
        case DataTypeKind::Bool: base = "bool"; break;
        case DataTypeKind::Char: base = "char"; break;
        case DataTypeKind::Double: base = "double"; break;
        case DataTypeKind::Void: base = "void"; break;
        case DataTypeKind::Pointer: base = "pointer"; break;
        case DataTypeKind::Class: base = tipo.name; break;
    }
    for (int i = 0; i < tipo.pointerLevel; ++i) base += "*";
    return base;
}

std::string nomeOperacao(Operation op) {
    switch (op) {
        case Operation::AddInt: return "ADD_INT";
        case Operation::SubInt: return "SUB_INT";
        case Operation::MulInt: return "MUL_INT";
        case Operation::DivInt: return "DIV_INT";
        case Operation::Mod: return "MOD";
        case Operation::AddDouble: return "ADD_DOUBLE";
        case Operation::SubDouble: return "SUB_DOUBLE";
        case Operation::MulDouble: return "MUL_DOUBLE";
        case Operation::DivDouble: return "DIV_DOUBLE";
        case Operation::Min: return "NEG";
        case Operation::Not: return "NOT";
        case Operation::Copy: return "COPY";
        case Operation::Goto: return "GOTO";
        case Operation::IfLt: return "IF_LT";
        case Operation::IfLe: return "IF_LE";
        case Operation::IfGt: return "IF_GT";
        case Operation::IfGe: return "IF_GE";
        case Operation::IfEq: return "IF_EQ";
        case Operation::IfNe: return "IF_NE";
        case Operation::IfFalse: return "IF_FALSE";
        case Operation::Label: return "LABEL";
        case Operation::Param: return "PARAM";
        case Operation::Call: return "CALL";
        case Operation::Return: return "RETURN";
        case Operation::AddrOf: return "ADDR_OF";
        case Operation::Load: return "LOAD";
        case Operation::Store: return "STORE";
        case Operation::FieldLoad: return "FIELD_LOAD";
        case Operation::FieldStore: return "FIELD_STORE";
        case Operation::New: return "NEW";
        case Operation::Delete: return "DELETE";
    }
    return "UNKNOWN";
}

std::string imprimirOperando(const Operand& op) {
    switch (op.type) {
        case OpType::NoOp: return "";
        case OpType::Var:
        case OpType::Temp:
        case OpType::Label:
        case OpType::Fun:
        case OpType::Field:
        case OpType::Class:
            if (std::holds_alternative<std::string>(op.value))
                return std::get<std::string>(op.value);
            return "<texto-invalido>";
        case OpType::IntConst:
            return std::to_string(std::get<int>(op.value));
        case OpType::DoubleConst: {
            std::ostringstream ss;
            ss << std::setprecision(15) << std::get<double>(op.value);
            return ss.str();
        }
        case OpType::CharConst: {
            char c = std::get<char>(op.value);
            if (c == '\n') return "'\\n'";
            if (c == '\t') return "'\\t'";
            if (c == '\0') return "'\\0'";
            if (c == '\\') return "'\\\\'";
            if (c == '\'') return "'\\\''";
            return std::string("'") + c + "'";
        }
        case OpType::BoolConst:
            return std::get<bool>(op.value) ? "true" : "false";
        case OpType::Nullptr:
            return "nullptr";
    }
    return "<?>";
}

std::string imprimirInstrucao(const quadruple& q) {
    const std::string a = imprimirOperando(q.operand1);
    const std::string b = imprimirOperando(q.operand2);
    const std::string r = imprimirOperando(q.result);

    switch (q.op) {
        case Operation::Label: return r + ":";
        case Operation::Goto: return "GOTO " + r;
        case Operation::IfLt: case Operation::IfLe:
        case Operation::IfGt: case Operation::IfGe:
        case Operation::IfEq: case Operation::IfNe:
            return nomeOperacao(q.op) + " " + a + ", " + b + " GOTO " + r;
        case Operation::IfFalse:
            return "IF_FALSE " + a + " GOTO " + r;
        case Operation::Param:
            return "PARAM " + a;
        case Operation::Call:
            return "CALL " + a + ", " + b + (q.result.type == OpType::NoOp ? "" : " -> " + r);
        case Operation::Return:
            return q.operand1.type == OpType::NoOp ? "RETURN" : "RETURN " + a;
        case Operation::Copy:
            return r + " = " + a;
        case Operation::Min: case Operation::Not:
            return r + " = " + nomeOperacao(q.op) + " " + a;
        case Operation::AddrOf:
            return r + " = &" + a;
        case Operation::Load:
            return r + " = *" + a;
        case Operation::Store:
            return "*" + r + " = " + a;
        case Operation::FieldLoad:
            return r + " = " + a + "." + b;
        case Operation::FieldStore:
            return r + "." + b + " = " + a;
        case Operation::New:
            return r + " = NEW" + (a.empty() ? "" : " " + a);
        case Operation::Delete:
            return "DELETE " + a;
        default:
            return r + " = " + a + " " + nomeOperacao(q.op) + " " + b;
    }
}

} // namespace

void imprimirProgramaTAC(const ProgramaTAC& programa, std::ostream& saida) {
    saida << "PROGRAMA TAC\n";
    saida << "Entrada: " << programa.get_entrada() << "\n\n";

    for (const auto& [nomeClasse, campos] : programa.get_classes()) {
        saida << "CLASS " << nomeClasse << " {\n";
        for (const Campo& campo : campos) {
            saida << "    " << nomeTipo(campo.tipo) << " " << campo.nome << ";\n";
        }
        saida << "}\n\n";
    }

    for (const TAC& funcao : programa.get_funcoes()) {
        saida << "FUNCTION " << funcao.ler_nome_funcao() << "(";
        const auto& parametros = funcao.get_parametros();
        for (size_t i = 0; i < parametros.size(); ++i) {
            if (i) saida << ", ";
            saida << nomeTipo(parametros[i].tipo) << " " << parametros[i].nome;
        }
        saida << ") {\n";

        const auto& codigo = funcao.ler_quadrupla();
        for (size_t i = 0; i < codigo.size(); ++i) {
            const quadruple& q = codigo[i];
            if (q.op == Operation::Label) {
                saida << "    " << imprimirInstrucao(q) << "\n";
            } else {
                saida << "    " << std::setw(4) << std::setfill('0') << i
                      << ": " << imprimirInstrucao(q) << "\n";
            }
        }
        saida << "}\n\n";
    }
}

std::string imprimirProgramaTAC(const ProgramaTAC& programa) {
    std::ostringstream saida;
    imprimirProgramaTAC(programa, saida);
    return saida.str();
}
