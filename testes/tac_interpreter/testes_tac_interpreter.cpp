#include "../../tac_interpreter/tac_interpreter.hpp"
#include "../../tac_generator/tac_printer.hpp"
#include "../../tac_generator/tac_generator.hpp"
#include "../../lexer/lexer.hpp"
#include "../../parser/parser.hpp"
#include "../../typechecker/typechecker.hpp"

#include <iostream>
#include <string>
#include <functional>
#include <variant>

//Auxiliares para executar um teste
int testesPassados = 0;
int testesTotais = 0;

void executarTeste(const std::string& nome, const std::function<bool()>& teste) {
    testesTotais++;
    try {
        if (teste()) {
            testesPassados++;
            std::cout << "[ OK ] " << nome << "\n";
        } else {
            std::cout << "[FAIL] " << nome << "\n";
        }

    } catch (const std::exception& e) {
        std::cout << "[ERRO] " << nome << " | " << e.what() << "\n";
    }
}

//Operações aritméticas
bool testarAritmetica() {
    ProgramaTAC programa;
    TAC main("main");
    main.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    main.registrar_simbolo("%t2", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    main.registrar_simbolo("%t3", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    
    main.inserir_quad({Operation::AddInt, Operand{OpType::IntConst, 10}, Operand{OpType::IntConst, 5}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::SubInt, Operand{OpType::Temp, std::string("%t1")}, Operand{OpType::IntConst, 3}, Operand{OpType::Temp, std::string("%t2")}});
    main.inserir_quad({Operation::MulInt, Operand{OpType::Temp, std::string("%t2")}, Operand{OpType::IntConst, 2}, Operand{OpType::Temp, std::string("%t3")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t3")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");

    TacInterpreter interpreter;

    TacValue resultado = interpreter.executar(programa);

    return std::holds_alternative<int>(resultado) && std::get<int>(resultado) == 24;
}

//Desvios condicionais
bool testarDesvios() {

    ProgramaTAC programa;

    TAC main("main");

    main.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    main.registrar_simbolo("%t2", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);

    //10 < 20: desvia para L1
    main.inserir_quad({Operation::IfLt, Operand{OpType::IntConst, 10}, Operand{OpType::IntConst, 20}, Operand{OpType::Label, std::string("L1")}});

    //Este trecho nao deve ser executado
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 0}, {}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Goto, {}, {}, Operand{OpType::Label, std::string("L2")}});
    main.inserir_quad({Operation::Label, {}, {}, Operand{OpType::Label, std::string("L1")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 42}, {}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Label, {}, {}, Operand{OpType::Label, std::string("L2")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t1")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");

    TacInterpreter interpreter;
    TacValue resultado = interpreter.executar(programa);

    return std::holds_alternative<int>(resultado) && std::get<int>(resultado) == 42;
}

//Chamada de função
bool testarChamadaFuncao() {
    ProgramaTAC programa;
    //Funcao soma
    TAC soma("soma");

    soma.registrar_param("a", DataType{DataTypeKind::Int, "", 0});
    soma.registrar_param("b", DataType{DataTypeKind::Int, "", 0});
    soma.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    soma.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t1")}});
    soma.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t1")}, {}, {}});

    programa.adicionar_funcao(std::move(soma));

    //Funcao main
    TAC main("main");

    main.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);

    main.inserir_quad({Operation::Param, Operand{OpType::IntConst, 15}, {}, {}});
    main.inserir_quad({Operation::Param, Operand{OpType::IntConst, 25}, {}, {}});
    main.inserir_quad({Operation::Call, Operand{OpType::Fun, std::string("soma")}, Operand{OpType::IntConst, 2}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t1")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");

    TacInterpreter interpreter;
    TacValue resultado = interpreter.executar(programa);

    return std::holds_alternative<int>(resultado) && std::get<int>(resultado) == 40;
}

//Ponteiros
bool testarPonteiros() {

    ProgramaTAC programa;

    TAC main("main");

    main.registrar_simbolo("x", DataType{DataTypeKind::Int, "", 0}, SymbolType::Local);
    main.registrar_simbolo("p", DataType{DataTypeKind::Int, "", 1}, SymbolType::Local);
    main.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);

    //x = 10
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 10}, {}, Operand{OpType::Var, std::string("x")}});
    //p = &x
    main.inserir_quad({Operation::AddrOf, Operand{OpType::Var, std::string("x")}, {}, Operand{OpType::Var, std::string("p")}});
    //*p = 30
    main.inserir_quad({Operation::Store, Operand{OpType::IntConst, 30}, {}, Operand{OpType::Var, std::string("p")}});
    //t1 = *p
    main.inserir_quad({Operation::Load, Operand{OpType::Var, std::string("p")}, {}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t1")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");

    TacInterpreter interpreter;
    TacValue resultado = interpreter.executar(programa);

    return std::holds_alternative<int>(resultado) && std::get<int>(resultado) == 30;
}

//Objetos e campos
bool testarObjetos() {

    ProgramaTAC programa;

    //Definição da classe pessoa
    std::vector<Campo> campos;

    campos.push_back({"idade", DataType{DataTypeKind::Int, "", 0}});

    programa.registrar_classe("Pessoa", campos);

    //Funcao main
    TAC main("main");

    main.registrar_simbolo("p", DataType{DataTypeKind::Class, "Pessoa", 1}, SymbolType::Local);
    main.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);

    //p = new Pessoa
    main.inserir_quad({Operation::New, Operand{OpType::Class, std::string("Pessoa")}, {}, Operand{OpType::Var, std::string("p")}});
    //p->idade = 35
    main.inserir_quad({Operation::FieldStore, Operand{OpType::IntConst, 35}, Operand{OpType::Field, std::string("idade")}, Operand{OpType::Var, std::string("p")}});
    //t1 = p->idade
    main.inserir_quad({Operation::FieldLoad, Operand{OpType::Var, std::string("p")}, Operand{OpType::Field, std::string("idade")}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t1")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");

    TacInterpreter interpreter;
    TacValue resultado = interpreter.executar(programa);

    return std::holds_alternative<int>(resultado) && std::get<int>(resultado) == 35;
}


//Recursao: fatorial(5) = 120
bool testarRecursao() {

    ProgramaTAC programa;
    TAC fatorial("fatorial");

    fatorial.registrar_param("n", DataType{DataTypeKind::Int, "", 0});
    fatorial.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    fatorial.registrar_simbolo("%t2", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    fatorial.registrar_simbolo("%t3", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);

    fatorial.inserir_quad({Operation::IfLe, Operand{OpType::Var, std::string("n")}, Operand{OpType::IntConst, 1}, Operand{OpType::Label, std::string("L_base")}});
    fatorial.inserir_quad({Operation::SubInt, Operand{OpType::Var, std::string("n")}, Operand{OpType::IntConst, 1}, Operand{OpType::Temp, std::string("%t1")}});
    fatorial.inserir_quad({Operation::Param, Operand{OpType::Temp, std::string("%t1")}, {}, {}});
    fatorial.inserir_quad({Operation::Call, Operand{OpType::Fun, std::string("fatorial")}, Operand{OpType::IntConst, 1}, Operand{OpType::Temp, std::string("%t2")}});
    fatorial.inserir_quad({Operation::MulInt, Operand{OpType::Var, std::string("n")}, Operand{OpType::Temp, std::string("%t2")}, Operand{OpType::Temp, std::string("%t3")}});
    fatorial.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t3")}, {}, {}});
    fatorial.inserir_quad({Operation::Label, {}, {}, Operand{OpType::Label, std::string("L_base")}});
    fatorial.inserir_quad({Operation::Return, Operand{OpType::IntConst, 1}, {}, {}});
    programa.adicionar_funcao(std::move(fatorial));

    TAC main("main");

    main.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);

    main.inserir_quad({Operation::Param, Operand{OpType::IntConst, 5}, {}, {}});
    main.inserir_quad({Operation::Call, Operand{OpType::Fun, std::string("fatorial")}, Operand{OpType::IntConst, 1}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t1")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");

    TacInterpreter interpretador;
    TacValue resultado = interpretador.executar(programa);

    return std::holds_alternative<int>(resultado) && std::get<int>(resultado) == 120;
}

//Chamadas aninhadas: soma(1, multiplica(2, 3)) = 7
bool testarChamadasAninhadas() {
    
    ProgramaTAC programa;

    TAC soma("soma");
    
    soma.registrar_param("a", DataType{DataTypeKind::Int, "", 0});
    soma.registrar_param("b", DataType{DataTypeKind::Int, "", 0});
    soma.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    
    soma.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t1")}});
    soma.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t1")}, {}, {}});
    
    programa.adicionar_funcao(std::move(soma));

    TAC multiplica("multiplica");
    
    multiplica.registrar_param("a", DataType{DataTypeKind::Int, "", 0});
    multiplica.registrar_param("b", DataType{DataTypeKind::Int, "", 0});
    multiplica.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    
    multiplica.inserir_quad({Operation::MulInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t1")}});
    multiplica.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t1")}, {}, {}});
    
    programa.adicionar_funcao(std::move(multiplica));

    TAC main("main");
    
    main.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    main.registrar_simbolo("%t2", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    
    main.inserir_quad({Operation::Param, Operand{OpType::IntConst, 2}, {}, {}});
    main.inserir_quad({Operation::Param, Operand{OpType::IntConst, 3}, {}, {}});
    main.inserir_quad({Operation::Call, Operand{OpType::Fun, std::string("multiplica")}, Operand{OpType::IntConst, 2}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Param, Operand{OpType::IntConst, 1}, {}, {}});
    main.inserir_quad({Operation::Param, Operand{OpType::Temp, std::string("%t1")}, {}, {}});
    main.inserir_quad({Operation::Call, Operand{OpType::Fun, std::string("soma")}, Operand{OpType::IntConst, 2}, Operand{OpType::Temp, std::string("%t2")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t2")}, {}, {}});
    
    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");
    
    TacInterpreter interpretador;
    TacValue resultado = interpretador.executar(programa);
    
    return std::holds_alternative<int>(resultado) && std::get<int>(resultado) == 7;
}

bool testarDelete() {
    
    ProgramaTAC programa;
    
    TAC main("main");
    
    main.registrar_simbolo("p", DataType{DataTypeKind::Int, "", 1}, SymbolType::Local);
    
    main.inserir_quad({Operation::New, {}, {}, Operand{OpType::Var, std::string("p")}});
    main.inserir_quad({Operation::Delete, Operand{OpType::Var, std::string("p")}, {}, {}});
    main.inserir_quad({Operation::Return, Operand{OpType::IntConst, 1}, {}, {}});
    
    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");
    
    TacInterpreter interpretador;
    TacValue resultado = interpretador.executar(programa);
    
    return std::holds_alternative<int>(resultado) && std::get<int>(resultado) == 1;
}

bool testarDeleteNullptr() {
    
    ProgramaTAC programa;
    
    TAC main("main");
    
    main.inserir_quad({Operation::Delete, Operand{OpType::Nullptr, {}}, {}, {}});
    main.inserir_quad({Operation::Return, Operand{OpType::IntConst, 9}, {}, {}});
    
    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");
    
    TacInterpreter interpretador;
    TacValue resultado = interpretador.executar(programa);
    
    return std::holds_alternative<int>(resultado) && std::get<int>(resultado) == 9;
}

bool testarImpressaoTAC() {
    
    ProgramaTAC programa;
    
    TAC main("main");
    
    main.registrar_simbolo("%t1", DataType{DataTypeKind::Int, "", 0}, SymbolType::Temp);
    
    main.inserir_quad({Operation::AddInt, Operand{OpType::IntConst, 2}, Operand{OpType::IntConst, 3}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t1")}, {}, {}});
    
    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");
    
    std::string texto = imprimirProgramaTAC(programa);
    
    return texto.find("FUNCTION main") != std::string::npos && texto.find("ADD_INT") != std::string::npos;
}

bool testarGeracaoDeleteNoGenerator() {
    const std::string fonte = R"(
class Pessoa {
    int idade;
};
int main() {
    Pessoa* p = new Pessoa{20};
    delete p;
    return 0;
}
)";
    Lexer lexer;
    std::vector<ErroLexico> errosLexicos;
    std::vector<Token> tokens = lexer.tokenizar(fonte, errosLexicos);
    if (!errosLexicos.empty()) return false;
    
    Parser parser(std::move(tokens));
    std::unique_ptr<ProgramNode> ast = parser.parse();
    
    TypeChecker checker;
    checker.checar(ast.get());
    
    TacGenerator gerador;
    ProgramaTAC programa = gerador.gerar(ast.get());
    std::string texto = imprimirProgramaTAC(programa);
    if (texto.find("DELETE ") == std::string::npos) return false;
    
    TacInterpreter interpretador;
    TacValue resultado = interpretador.executar(programa);
    
    return std::holds_alternative<int>(resultado) && std::get<int>(resultado) == 0;
}

bool testarDeleteDuploRejeitado() {
    
    ProgramaTAC programa;
    
    TAC main("main");
    
    main.registrar_simbolo("p", DataType{DataTypeKind::Int, "", 1}, SymbolType::Local);
    main.registrar_simbolo("q", DataType{DataTypeKind::Int, "", 1}, SymbolType::Local);
    
    main.inserir_quad({Operation::New, {}, {}, Operand{OpType::Var, std::string("p")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::Var, std::string("p")}, {}, Operand{OpType::Var, std::string("q")}});
    main.inserir_quad({Operation::Delete, Operand{OpType::Var, std::string("p")}, {}, {}});
    main.inserir_quad({Operation::Delete, Operand{OpType::Var, std::string("q")}, {}, {}});
    main.inserir_quad({Operation::Return, Operand{OpType::IntConst, 0}, {}, {}});
    
    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");
    
    try { TacInterpreter interpretador; (void)interpretador.executar(programa); }
    catch (const TacRuntimeException&) { return true; }
    
    return false;
}

bool testarDeleteMemoriaNaoAlocadaRejeitado() {
    
    ProgramaTAC programa;
    
    TAC main("main");
    
    main.registrar_simbolo("x", DataType{DataTypeKind::Int, "", 0}, SymbolType::Local);
    main.registrar_simbolo("p", DataType{DataTypeKind::Int, "", 1}, SymbolType::Local);
    
    main.inserir_quad({Operation::AddrOf, Operand{OpType::Var, std::string("x")}, {}, Operand{OpType::Var, std::string("p")}});
    main.inserir_quad({Operation::Delete, Operand{OpType::Var, std::string("p")}, {}, {}});
    main.inserir_quad({Operation::Return, Operand{OpType::IntConst, 0}, {}, {}});
    
    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");
    
    try { TacInterpreter interpretador; (void)interpretador.executar(programa); }
    catch (const TacRuntimeException&) { return true; }
    
    return false;
}

int main() {

    std::cout << "============================================\n" << " TESTES DO INTERPRETADOR DE TAC\n" << "============================================\n\n";

    executarTeste("Operacoes aritmeticas", testarAritmetica);
    executarTeste("Desvios condicionais", testarDesvios);
    executarTeste("Chamadas de funcoes", testarChamadaFuncao);
    executarTeste("Operacoes com ponteiros", testarPonteiros);
    executarTeste("Alocacao de objetos e campos", testarObjetos);
    executarTeste("Recursao", testarRecursao);
    executarTeste("Chamadas aninhadas", testarChamadasAninhadas);
    executarTeste("Delete", testarDelete);
    executarTeste("Delete nullptr", testarDeleteNullptr);
    executarTeste("Impressao textual do TAC", testarImpressaoTAC);
    executarTeste("Geracao e execucao de delete pelo pipeline", testarGeracaoDeleteNoGenerator);
    executarTeste("Delete duplo deve ser rejeitado", testarDeleteDuploRejeitado);
    executarTeste("Delete de memoria nao alocada deve ser rejeitado", testarDeleteMemoriaNaoAlocadaRejeitado);

    std::cout << "\n============================================\n";
    std::cout << "RESULTADO: " << testesPassados << " / " << testesTotais << " testes passaram.\n";
    std::cout << "============================================\n";

    return testesPassados == testesTotais ? 0 : 1;
}
