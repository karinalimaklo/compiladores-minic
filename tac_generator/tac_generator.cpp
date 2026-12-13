#include "tac_generator.hpp"
#include <vector>
#include <string>
#include <iostream>
#include <stdexcept>
#include <utility>

ProgramaTAC TacGenerator::gerar(ProgramNode* raiz) {
    if (raiz) {
        raiz->accept(this);
    }
    return std::move(programa);
}

//Cria um temporario novo, ja registrado na tabela da funcao atual
Operand TacGenerator::gerar_temporario(const DataType& tipo) {
    contador_temp++;
    std::string nome = "%t" + std::to_string(contador_temp);
    if (!funcao_atual->registrar_simbolo(nome, tipo, SymbolType::Temp)) {
        throw std::runtime_error("Erro do gerador TAC: temporario '" + nome + "' registrado duas vezes.");
    }
    return Operand{OpType::Temp, nome};
}

Operation TacGenerator::verificar_op_binaria(BinaryOp operacao, const DataType& tipoOperandos) {
    bool ehDouble = (tipoOperandos.kind == DataTypeKind::Double && tipoOperandos.pointerLevel == 0);

    switch (operacao) {
        case BinaryOp::Add: return ehDouble ? Operation::AddDouble : Operation::AddInt;
        case BinaryOp::Sub: return ehDouble ? Operation::SubDouble : Operation::SubInt;
        case BinaryOp::Mul: return ehDouble ? Operation::MulDouble : Operation::MulInt;
        case BinaryOp::Div: return ehDouble ? Operation::DivDouble : Operation::DivInt;
        case BinaryOp::Mod: return Operation::Mod;

        case BinaryOp::LessThan:     return Operation::IfLt;
        case BinaryOp::LessEqual:    return Operation::IfLe;
        case BinaryOp::GreaterThan:  return Operation::IfGt;
        case BinaryOp::GreaterEqual: return Operation::IfGe;
        case BinaryOp::Equal:        return Operation::IfEq;
        case BinaryOp::NotEqual:     return Operation::IfNe;

        case BinaryOp::LogicalAnd:
        case BinaryOp::LogicalOr:
            throw std::runtime_error("Erro do gerador TAC: '&&' e '||' sao traduzidos com desvios, nao com uma operacao.");
    }
    throw std::runtime_error("Erro do gerador TAC: operador binario desconhecido.");
}

Operation TacGenerator::verificar_op_unaria(UnaryOp operacao) {
    switch (operacao) {
        case UnaryOp::LogicalNot: return Operation::Not;
        case UnaryOp::Negate:     return Operation::Min;
        case UnaryOp::AddressOf:  return Operation::AddrOf;
        case UnaryOp::Deref:      return Operation::Load;
    }
    throw std::runtime_error("Erro do gerador TAC: operador unario desconhecido.");
}

bool TacGenerator::eh_aritmetico(BinaryOp op) {
    switch (op) {
        case BinaryOp::Add:
        case BinaryOp::Sub:
        case BinaryOp::Mul:
        case BinaryOp::Div:
        case BinaryOp::Mod:
            return true;
        case BinaryOp::LessThan:
        case BinaryOp::LessEqual:
        case BinaryOp::GreaterThan:
        case BinaryOp::GreaterEqual:
        case BinaryOp::Equal:
        case BinaryOp::NotEqual:
        case BinaryOp::LogicalAnd:
        case BinaryOp::LogicalOr:
            return false;
    }
    throw std::runtime_error("Erro  do gerador TAC: operador binario desconhecido.");
}

//Produz um valor bool num temporario a partir de uma condicao
void TacGenerator::gerar_valor_booleano(ExpressionNode* expr) {
    Operand temp = gerar_temporario(DataType{DataTypeKind::Bool, "", 0});
    contador_rotulo++;
    Operand rotuloF {OpType::Label, "L" + std::to_string(contador_rotulo)};
    contador_rotulo++;
    Operand rotuloFim {OpType::Label, "L" + std::to_string(contador_rotulo)};

    funcao_atual->inserir_quad(quadruple{Operation::Copy, Operand{OpType::BoolConst, true}, {}, temp});
    gerar_condicao(expr, rotuloFim, rotuloF);
    funcao_atual->inserir_quad(quadruple{Operation::Label, {}, {}, rotuloF});
    funcao_atual->inserir_quad(quadruple{Operation::Copy, Operand{OpType::BoolConst, false}, {}, temp});
    funcao_atual->inserir_quad(quadruple{Operation::Label, {}, {}, rotuloFim});

    ultimo_endereco = temp;
}

//Gera desvios para uma expressao booleana 
void TacGenerator::gerar_condicao(ExpressionNode* expr, const Operand& rotuloV, const Operand& rotuloF) {

    if (auto bin = dynamic_cast<BinaryExprNode*>(expr)) {

        //a && b: b so e testado se a for verdadeiro
        if (bin->op == BinaryOp::LogicalAnd) {
            contador_rotulo++;
            Operand rotuloMeio {OpType::Label, "L" + std::to_string(contador_rotulo)};
            gerar_condicao(bin->esquerda.get(), rotuloMeio, rotuloF);
            funcao_atual->inserir_quad(quadruple{Operation::Label, {}, {}, rotuloMeio});
            gerar_condicao(bin->direita.get(), rotuloV, rotuloF);
            return;
        }

        //a || b: b so e testado se a for falso
        if (bin->op == BinaryOp::LogicalOr) {
            contador_rotulo++;
            Operand rotuloMeio {OpType::Label, "L" + std::to_string(contador_rotulo)};
            gerar_condicao(bin->esquerda.get(), rotuloV, rotuloMeio);
            funcao_atual->inserir_quad(quadruple{Operation::Label, {}, {}, rotuloMeio});
            gerar_condicao(bin->direita.get(), rotuloV, rotuloF);
            return;
        }

        //relacional (a < b, a == b..)-> um desvio condicional e um incondicional
        if (!eh_aritmetico(bin->op)) {
            bin->esquerda->accept(this);
            Operand operando1 = ultimo_endereco;
            bin->direita->accept(this);
            Operand operando2 = ultimo_endereco;

            Operation desvio = verificar_op_binaria(bin->op, bin->esquerda->tipo);
            funcao_atual->inserir_quad(quadruple{desvio, operando1, operando2, rotuloV});
            funcao_atual->inserir_quad(quadruple{Operation::Goto, {}, {}, rotuloF});
            return;
        }
    }

    //!a: troca os destinos
    if (auto un = dynamic_cast<UnaryExprNode*>(expr)) {
        if (un->op == UnaryOp::LogicalNot) {
            gerar_condicao(un->fator.get(), rotuloF, rotuloV);
            return;
        }
    }

    //Literal true/false: desvio direto
    if (auto lit = dynamic_cast<LiteralNode*>(expr)) {
        if (lit->tipoLiteral.kind == DataTypeKind::Bool) {
            Operand resultado;
            if(lit->valor == "true") {
                resultado = rotuloV;
            } else {
                resultado = rotuloF;
            }
            funcao_atual->inserir_quad(quadruple{Operation::Goto, {}, {}, resultado});
            return;
        }
    }

    //Qualquer outra expressao bool-> calcula o valor e testa
    expr->accept(this);
    Operand valor = ultimo_endereco;
    funcao_atual->inserir_quad(quadruple{Operation::IfFalse, valor, {}, rotuloF});
    funcao_atual->inserir_quad(quadruple{Operation::Goto, {}, {}, rotuloV});
}

void TacGenerator::visit(ProgramNode* node) {
    //Registra os campos de todas as classes antes de gerar qualquer funcao
    for (const auto& classe : node->classes_structs) {
        auto struct_node = static_cast<StructClassDeclStmtNode*>(classe.get());
        std::vector<Campo> campos;
        for (const auto& campo : struct_node->campos) {
            campos.push_back(Campo{campo.nome, campo.tipo});
        }
        if (!programa.registrar_classe(struct_node->nome, campos)) {
            throw std::runtime_error("Erro do gerador TAC: classe '" + struct_node->nome + "' registrada duas vezes.");
        }
    }

    //Gera os metodos de cada classe como funcoes comuns (Classe::metodo)
    for (const auto& classe : node->classes_structs) {
        auto struct_node = static_cast<StructClassDeclStmtNode*>(classe.get());
        classe_atual = struct_node->nome;
        for (const auto& metodo : struct_node->metodos) {
            metodo->accept(this);
        }
    }
    classe_atual.clear();

    for (const auto& funcao : node->funcoes) {
        funcao->accept(this);
    }

    if (node->funcaoMain) {
        node->funcaoMain->accept(this);
        programa.definir_entrada(node->funcaoMain->nome);
    }
}

void TacGenerator::visit(FunctionNode* node) {
    std::string nome_func;
    if (node->isMetodo) {
        nome_func = classe_atual + "::" + node->nome;
    } else {
        nome_func = node->nome;
    }

    TAC tac_funcao{nome_func};
    funcao_atual = &tac_funcao;

    //Nos metodos, 'this' e sempre o primeiro parametro
    if (node->isMetodo) {
        if (!tac_funcao.registrar_param("this", DataType{DataTypeKind::Class, classe_atual, 1})) {
            throw std::runtime_error("Erro do gerador TAC: parametro 'this' duplicado em '" + nome_func + "'.");
        }
    }
    for (const auto& parametro : node->parametros) {
        if (!tac_funcao.registrar_param(parametro.nome_unico, parametro.tipo)) {
            throw std::runtime_error("Erro do gerador TAC: parametro '" + parametro.nome_unico + "' duplicado em '" + nome_func + "'.");
        }
    }

    if (node->bloco != nullptr) {
        node->bloco->accept(this);
    }

    //Garante que toda funcao termina com um return (necessario nas funcoes void)
    tac_funcao.inserir_quad(quadruple{Operation::Return, {}, {}, {}});

    if (!pilha_lacos.empty()) {
        throw std::runtime_error("Erro do gerador TAC: laco nao fechado em '" + nome_func + "'.");
    }

    if (!programa.adicionar_funcao(std::move(tac_funcao))) {
        throw std::runtime_error("Erro do gerador TAC: funcao '" + nome_func + "' definida duas vezes.");
    }
    funcao_atual = nullptr;
}

void TacGenerator::visit(StructClassDeclStmtNode* node) {

}

void TacGenerator::visit(LiteralNode* node) {
    switch (node->tipoLiteral.kind) {
        case DataTypeKind::Int:
            ultimo_endereco = Operand{OpType::IntConst, std::stoi(node->valor)};
            return;
        case DataTypeKind::Double:
            ultimo_endereco = Operand{OpType::DoubleConst, std::stod(node->valor)};
            return;
        case DataTypeKind::Char: {
            const std::string& val = node->valor;
            ultimo_endereco = Operand{OpType::CharConst, node->valor[1]};
            return;
        }
        case DataTypeKind::Bool:
            ultimo_endereco = Operand{OpType::BoolConst, node->valor == "true"};
            return;
        case DataTypeKind::Void:
            if (node->valor == "nullptr") {
                ultimo_endereco = Operand{OpType::Nullptr, {}};
                return;
            }
            break;
        default:
            break;
    }
    throw std::runtime_error("Erro do gerador TAC: literal de tipo nao suportado: '" + node->valor + "'.");
}

void TacGenerator::visit(IdentifierNode* node) {
    if (node->eh_campo) {
        //Atributo implicito dentro de um metodo: x significa this->x
        Operand temp = gerar_temporario(node->tipo);
        funcao_atual->inserir_quad(quadruple{Operation::FieldLoad, Operand{OpType::Var, std::string("this")}, Operand{OpType::Field, node->nome}, temp});
        ultimo_endereco = temp;
    } else {
        if (node->nome_unico.empty()) {
            throw std::runtime_error("Erro do gerador TAC: identificador '" + node->nome + "' sem nome unico.");
        }
        ultimo_endereco = Operand{OpType::Var, node->nome_unico};
    }
}

void TacGenerator::visit(BinaryExprNode* node) {
    if (eh_aritmetico(node->op)) {
        node->esquerda->accept(this);
        Operand operando1 = ultimo_endereco;
        node->direita->accept(this);
        Operand operando2 = ultimo_endereco;

        Operation tipo_op = verificar_op_binaria(node->op, node->esquerda->tipo);
        Operand temp = gerar_temporario(node->tipo);
        funcao_atual->inserir_quad(quadruple{tipo_op, operando1, operando2, temp});
        ultimo_endereco = temp;
    } else {
        //Relacionais e logicos: o valor bool e produzido com desvios
        gerar_valor_booleano(node);
    }
}

void TacGenerator::visit(UnaryExprNode* node) {
    if (node->op == UnaryOp::AddressOf) {
        if (auto interno = dynamic_cast<UnaryExprNode*>(node->fator.get())) {
            if (interno->op == UnaryOp::Deref) {
                interno->fator->accept(this);
                return;
            }
        }
        auto id = dynamic_cast<IdentifierNode*>(node->fator.get());
        if (id == nullptr || id->eh_campo) {
            throw std::runtime_error("Erro do gerador TAC: endereco de campo ainda nao suportado.");
        }
        if (!funcao_atual->tornar_marcado(id->nome_unico)) {
            throw std::runtime_error("Erro do gerador TAC: variavel '" + id->nome_unico + "' nao registrada.");
        }
        Operand temp = gerar_temporario(node->tipo);
        funcao_atual->inserir_quad(quadruple{Operation::AddrOf, Operand{OpType::Var, id->nome_unico}, {}, temp});
        ultimo_endereco = temp;
        return;
    }

    node->fator->accept(this);
    Operand operando = ultimo_endereco;
    Operand temp = gerar_temporario(node->tipo);
    funcao_atual->inserir_quad(quadruple{verificar_op_unaria(node->op), operando, {}, temp});
    ultimo_endereco = temp;
}

void TacGenerator::visit(IncDecExprNode* node) {
    Operand variavel{OpType::Var, node->id_unico};
    Operation op = (node->op == IncDecOp::Increment) ? Operation::AddInt : Operation::SubInt;
    funcao_atual->inserir_quad(quadruple{op, variavel, Operand{OpType::IntConst, 1}, variavel});

    Operand temp = gerar_temporario(node->tipo);
    funcao_atual->inserir_quad(quadruple{Operation::Copy, variavel, {}, temp});
    ultimo_endereco = temp;
}

void TacGenerator::visit(FunctionCallExprNode* node) {
    //Avalia todos os argumentos antes de emitir os param:
    std::vector<Operand> args;
    for (const auto& arg : node->argumentos) {
        arg->accept(this);
        args.push_back(ultimo_endereco);
    }

    std::string nome = node->nomeFuncao;
    int quantidade = static_cast<int>(args.size());

    if (node->eh_metodo) {
        nome = classe_atual + "::" + node->nomeFuncao;
        funcao_atual->inserir_quad(quadruple{Operation::Param, Operand{OpType::Var, std::string("this")}, {}, {}});
        quantidade++;
    }
    for (const auto& a : args) {
        funcao_atual->inserir_quad(quadruple{Operation::Param, a, {}, {}});
    }

    Operand resultado;
    bool ehVoid = (node->tipo.kind == DataTypeKind::Void && node->tipo.pointerLevel == 0);
    if (!ehVoid) {
        resultado = gerar_temporario(node->tipo);
    }
    funcao_atual->inserir_quad(quadruple{Operation::Call, Operand{OpType::Fun, nome}, Operand{OpType::IntConst, quantidade}, resultado});
    ultimo_endereco = resultado;
}

void TacGenerator::visit(MemberAccessExprNode* node) {
    //O endereco base e sempre um ponteiro para o objeto: obj.x vira (&obj)->x
    node->objeto->accept(this);
    Operand base = ultimo_endereco;
    if (!node->isArrow) {
        DataType tipoPonteiro = node->objeto->tipo;
        tipoPonteiro.pointerLevel = 1;
        Operand ponteiro = gerar_temporario(tipoPonteiro);
        funcao_atual->inserir_quad(quadruple{Operation::AddrOf, base, {}, ponteiro});
        base = ponteiro;
    }

    //Leitura de campo
    if (!node->isMetodo) {
        Operand temp = gerar_temporario(node->tipo);
        funcao_atual->inserir_quad(quadruple{Operation::FieldLoad, base, Operand{OpType::Field, node->nomeMembro}, temp});
        ultimo_endereco = temp;
        return;
    }

    //Chamada de metodo: o objeto vira o primeiro parametro (o this do metodo)
    std::vector<Operand> args;
    for (const auto& arg : node->metodo->argumentos) {
        arg->accept(this);
        args.push_back(ultimo_endereco);
    }
    funcao_atual->inserir_quad(quadruple{Operation::Param, base, {}, {}});
    for (const auto& a : args) {
        funcao_atual->inserir_quad(quadruple{Operation::Param, a, {}, {}});
    }

    std::string nome = node->objeto->tipo.name + "::" + node->nomeMembro;
    Operand resultado;
    bool ehVoid = (node->tipo.kind == DataTypeKind::Void && node->tipo.pointerLevel == 0);
    if (!ehVoid) {
        resultado = gerar_temporario(node->tipo);
    }
    int quantidade = static_cast<int>(args.size()) + 1;
    funcao_atual->inserir_quad(quadruple{Operation::Call, Operand{OpType::Fun, nome}, Operand{OpType::IntConst, quantidade}, resultado});
    ultimo_endereco = resultado;
}

void TacGenerator::visit(BlockStmtNode* node) {
    for (const auto& comando : node->comandos) {
        if (comando) {
            comando->accept(this);
        }
    }
}

void TacGenerator::visit(VariableDeclStmtNode* node) {
    const DataType& tipo = node->tipoBasico;

    for (const auto& decl : node->declaradores) {
        if (!funcao_atual->registrar_simbolo(decl.nome_unico, tipo, SymbolType::Local)) {
            throw std::runtime_error("Erro do gerador TAC: variavel '" + decl.nome_unico + "' declarada duas vezes.");
        }
        Operand destino{OpType::Var, decl.nome_unico};

        if (decl.inicializador) {
            decl.inicializador->accept(this);
            funcao_atual->inserir_quad(quadruple{Operation::Copy, ultimo_endereco, {}, destino});
            continue;
        }

        //Sem inicializador
        if (tipo.pointerLevel > 0) {
            funcao_atual->inserir_quad(quadruple{Operation::Copy, Operand{OpType::Nullptr, {}}, {}, destino});
        } else if (tipo.kind == DataTypeKind::Class) {
            //Objeto de nivel 0
            Operand ponteiro = gerar_temporario(DataType{DataTypeKind::Class, tipo.name, 1});
            funcao_atual->inserir_quad(quadruple{Operation::New, Operand{OpType::Class, tipo.name}, {}, ponteiro});
            funcao_atual->inserir_quad(quadruple{Operation::Load, ponteiro, {}, destino});
        } else {
            Operand padrao;
            switch (tipo.kind) {
                case DataTypeKind::Int:    padrao = Operand{OpType::IntConst, 0}; break;
                case DataTypeKind::Double: padrao = Operand{OpType::DoubleConst, 0.0}; break;
                case DataTypeKind::Char:   padrao = Operand{OpType::CharConst, '\0'}; break;
                case DataTypeKind::Bool:   padrao = Operand{OpType::BoolConst, false}; break;
                default:
                    throw std::runtime_error("Erro do gerador TAC: tipo sem valor padrao na variavel '" + decl.nome + "'.");
            }
            funcao_atual->inserir_quad(quadruple{Operation::Copy, padrao, {}, destino});
        }
    }
}

void TacGenerator::visit(AssignmentStmtNode* node) {
    node->direita->accept(this);
    Operand valor = ultimo_endereco;

    if (auto id = dynamic_cast<IdentifierNode*>(node->esquerda.get())) {
        if (id->eh_campo) {
            funcao_atual->inserir_quad(quadruple{Operation::FieldStore, valor, Operand{OpType::Field, id->nome}, Operand{OpType::Var, std::string("this")}});
        } else {
            funcao_atual->inserir_quad(quadruple{Operation::Copy, valor, {}, Operand{OpType::Var, id->nome_unico}});
        }
        return;
    }

    if (auto mem = dynamic_cast<MemberAccessExprNode*>(node->esquerda.get())) {
        mem->objeto->accept(this);
        Operand base = ultimo_endereco;
        if (!mem->isArrow) {
            DataType tipoPonteiro = mem->objeto->tipo;
            tipoPonteiro.pointerLevel = 1;
            Operand ponteiro = gerar_temporario(tipoPonteiro);
            funcao_atual->inserir_quad(quadruple{Operation::AddrOf, base, {}, ponteiro});
            base = ponteiro;
        }
        funcao_atual->inserir_quad(quadruple{Operation::FieldStore, valor, Operand{OpType::Field, mem->nomeMembro}, base});
        return;
    }

    if (auto un = dynamic_cast<UnaryExprNode*>(node->esquerda.get())) {
        if (un->op == UnaryOp::Deref) {
            un->fator->accept(this);
            Operand ponteiro = ultimo_endereco;
            funcao_atual->inserir_quad(quadruple{Operation::Store, valor, {}, ponteiro});
            return;
        }
    }

    throw std::runtime_error("Erro do gerador TAC: lado esquerdo de atribuicao nao suportado.");
}

void TacGenerator::visit(IfStmtNode* node) {
    contador_rotulo++;
    Operand rotuloThen{OpType::Label, "L" + std::to_string(contador_rotulo)};
    contador_rotulo++;
    Operand rotuloFim{OpType::Label, "L" + std::to_string(contador_rotulo)};

    Operand rotuloElse = rotuloFim;
    if (node->comandoElse) {
        contador_rotulo++;
        rotuloElse = Operand{OpType::Label, "L" + std::to_string(contador_rotulo)};
    }

    gerar_condicao(node->condicao.get(), rotuloThen, rotuloElse);

    funcao_atual->inserir_quad(quadruple{Operation::Label, {}, {}, rotuloThen});
    if (node->comandoThen) {
        node->comandoThen->accept(this);
    }

    if (node->comandoElse) {
        funcao_atual->inserir_quad(quadruple{Operation::Goto, {}, {}, rotuloFim});
        funcao_atual->inserir_quad(quadruple{Operation::Label, {}, {}, rotuloElse});
        node->comandoElse->accept(this);
    }

    funcao_atual->inserir_quad(quadruple{Operation::Label, {}, {}, rotuloFim});
}

void TacGenerator::visit(WhileStmtNode* node) {
    contador_rotulo++;
    Operand rotuloInicio{OpType::Label, "L" + std::to_string(contador_rotulo)};
    contador_rotulo++;
    Operand rotuloCorpo{OpType::Label, "L" + std::to_string(contador_rotulo)};
    contador_rotulo++;
    Operand rotuloFim{OpType::Label, "L" + std::to_string(contador_rotulo)};

    funcao_atual->inserir_quad(quadruple{Operation::Label, {}, {}, rotuloInicio});
    gerar_condicao(node->condicao.get(), rotuloCorpo, rotuloFim);
    funcao_atual->inserir_quad(quadruple{Operation::Label, {}, {}, rotuloCorpo});

    pilha_lacos.push_back(RotulosLaco{rotuloInicio, rotuloFim});
    if (node->comandoBody) {
        node->comandoBody->accept(this);
    }
    pilha_lacos.pop_back();

    funcao_atual->inserir_quad(quadruple{Operation::Goto, {}, {}, rotuloInicio});
    funcao_atual->inserir_quad(quadruple{Operation::Label, {}, {}, rotuloFim});
}

void TacGenerator::visit(BreakStmtNode* node) {
    (void)node;
    if (pilha_lacos.empty()) {
        throw std::runtime_error("Erro do gerador TAC: break fora de um laco.");
    }
    funcao_atual->inserir_quad(quadruple{Operation::Goto, {}, {}, pilha_lacos.back().sair});
}

void TacGenerator::visit(ContinueStmtNode* node) {
    (void)node;
    if (pilha_lacos.empty()) {
        throw std::runtime_error("Erro do gerador TAC: continue fora de um laco.");
    }
    funcao_atual->inserir_quad(quadruple{Operation::Goto, {}, {}, pilha_lacos.back().continuar});
}

void TacGenerator::visit(ReturnStmtNode* node) {
    if (node->expressao) {
        node->expressao->accept(this);
        funcao_atual->inserir_quad(quadruple{Operation::Return, ultimo_endereco, {}, {}});
    } else {
        funcao_atual->inserir_quad(quadruple{Operation::Return, {}, {}, {}});
    }
}

void TacGenerator::visit(ExpressionStmtNode* node) {
    if (node->expressao) {
        node->expressao->accept(this);
    }
}

void TacGenerator::visit(NewExprNode* node) {
    const DataType& alocado = node->tipo_result;
    Operand ponteiro = gerar_temporario(node->tipo);

    if (alocado.pointerLevel == 0) {
        funcao_atual->inserir_quad(quadruple{Operation::New, Operand{OpType::Class, alocado.name}, {}, ponteiro});

        if (!node->parametros.empty()) {
            const std::vector<Campo>* campos = programa.buscar_classe(alocado.name);
            if (campos == nullptr || campos->size() != node->parametros.size()) {
                throw std::runtime_error("Erro do gerador TAC: classe '" + alocado.name + "' inconsistente no new.");
            }
            for (size_t i = 0; i < node->parametros.size(); ++i) {
                node->parametros[i]->accept(this);
                funcao_atual->inserir_quad(quadruple{Operation::FieldStore, ultimo_endereco, Operand{OpType::Field, (*campos)[i].nome}, ponteiro});
            }
        }
    } else {
        funcao_atual->inserir_quad(quadruple{Operation::New, {}, {}, ponteiro});
        Operand inicial{OpType::Nullptr, {}};
        if (!node->parametros.empty()) {
            node->parametros[0]->accept(this);
            inicial = ultimo_endereco;
        }
        funcao_atual->inserir_quad(quadruple{Operation::Store, inicial, {}, ponteiro});
    }

    ultimo_endereco = ponteiro;
}

void TacGenerator::visit(DeleteStmtNode* node) {
    
    if (node == nullptr || node->expressao == nullptr) {
        throw std::runtime_error("Erro do gerador TAC: comando delete sem expressao.");
    }

    //Avalia a expressao que representa o ponteiro
    node->expressao->accept(this);
    //Guarda o operando que contem o ponteiro
    Operand ponteiro = ultimo_endereco;
    
    //Emite a instrucao de desalocacao
    funcao_atual->inserir_quad(quadruple{Operation::Delete, ponteiro, {}, {}});
}