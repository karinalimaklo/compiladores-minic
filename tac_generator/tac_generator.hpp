#pragma once
#include "../parser/ast.hpp"
#include "tac.hpp"
#include "program_tac.hpp"
#include <vector>
#include <unordered_map>
#include <string>

struct RotulosLaco {
    Operand continuar;
    Operand sair;
};

class TacGenerator : public ASTVisitor {
public:
    ProgramaTAC gerar(ProgramNode* raiz);
private:
    TAC* funcao_atual = nullptr;
    ProgramaTAC programa;
    Operand ultimo_endereco;
    int contador_temp = 0;
    int contador_rotulo = 0;
    std::vector<RotulosLaco> pilha_lacos;
    std::string classe_atual;
     //Nível Superior e Raiz
    void visit(ProgramNode* node) override;
    void visit(FunctionNode* node) override;
    void visit(StructClassDeclStmtNode* node) override;

    //Expressões (Geram um tipo em m_tipoExprAtual)
    void visit(LiteralNode* node) override;
    void visit(IdentifierNode* node) override;
    void visit(BinaryExprNode* node) override;
    void visit(UnaryExprNode* node) override;
    void visit(IncDecExprNode* node) override;
    void visit(FunctionCallExprNode* node) override;
    void visit(MemberAccessExprNode* node) override;

    //Comandos / Statements (Apenas validam regras, não alteram m_tipoExprAtual)
    void visit(BlockStmtNode* node) override;
    void visit(VariableDeclStmtNode* node) override;
    void visit(AssignmentStmtNode* node) override;
    void visit(IfStmtNode* node) override;
    void visit(WhileStmtNode* node) override;
    void visit(BreakStmtNode* node) override;
    void visit(ContinueStmtNode* node) override;
    void visit(ReturnStmtNode* node) override;
    void visit(ExpressionStmtNode* node) override;
    void visit(NewExprNode* node) override;
    void visit(DeleteStmtNode* node) override;

    //Utilitarias
    Operand gerar_temporario(const DataType& tipo);
    Operation verificar_op_binaria(BinaryOp operacao, const DataType& tipoOperandos);
    Operation  verificar_op_unaria(UnaryOp operacao);
    bool eh_aritmetico(BinaryOp op);
    void gerar_condicao(ExpressionNode* expr, const Operand& rotulo_verdadeiro, const Operand& rotulo_falso);
    void gerar_valor_booleano(ExpressionNode* expr);
};