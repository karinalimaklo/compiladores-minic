#include "../../tac_optimizer/tac_optimizer.hpp"
#include "../../tac_generator/tac_printer.hpp"
#include "../../tac_generator/tac_generator.hpp"
#include "../../tac_interpreter/tac_interpreter.hpp"
#include "../../lexer/lexer.hpp"
#include "../../parser/parser.hpp"
#include "../../typechecker/typechecker.hpp"

#include <functional>
#include <iostream>
#include <memory>
#include <string>
#include <variant>

namespace {

int testesPassados = 0;
int testesTotais = 0;

void executarTeste(const std::string& nome, const std::function<bool()>& teste) {
    ++testesTotais;
    try {
        if (teste()) {
            ++testesPassados;
            std::cout << "[ OK ] " << nome << '\n';
        } else {
            std::cout << "[FAIL] " << nome << '\n';
        }
    } catch (const std::exception& erro) {
        std::cout << "[FAIL] " << nome << ": " << erro.what() << '\n';
    }
}

DataType tipoInt() {
    return DataType{DataTypeKind::Int, "", 0};
}

void registrarInt(TAC& tac, const std::string& nome) {
    if (!tac.registrar_simbolo(nome, tipoInt(), SymbolType::Local))
        throw std::runtime_error("Falha ao registrar simbolo " + nome);
}

int contarOperacao(const TAC& tac, Operation op) {
    int total = 0;
    for (const auto& q : tac.ler_quadrupla())
        if (q.op == op) ++total;
    return total;
}

int contarOperacao(const ProgramaTAC& programa, Operation op) {
    int total = 0;
    for (const auto& funcao : programa.get_funcoes())
        total += contarOperacao(funcao, op);
    return total;
}

TacValue executar(const ProgramaTAC& programa) {
    TacInterpreter interpretador;
    return interpretador.executar(programa);
}

bool mesmoResultado(const ProgramaTAC& original, const ProgramaTAC& otimizado) {
    TacValue a = executar(original);
    TacValue b = executar(otimizado);
    return a == b;
}

ProgramaTAC criarProgramaLinear() {
    ProgramaTAC programa;
    TAC main("main");
    registrarInt(main, "a");
    registrarInt(main, "b");
    registrarInt(main, "%t1");
    registrarInt(main, "%t2");

    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 10}, {}, Operand{OpType::Var, std::string("a")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 20}, {}, Operand{OpType::Var, std::string("b")}});
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t1")}});
    //A ordem invertida deve ser reconhecida como a mesma expressao comutativa
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("b")}, Operand{OpType::Var, std::string("a")}, Operand{OpType::Temp, std::string("%t2")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t2")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");
    return programa;
}

bool testarCSELinear() {
    ProgramaTAC original = criarProgramaLinear();
    TacOptimizer optimizer;
    ProgramaTAC otimizado = optimizer.otimizarAvailableExpressions(original);

    return mesmoResultado(original, otimizado) &&
           contarOperacao(original, Operation::AddInt) == 2 &&
           contarOperacao(otimizado, Operation::AddInt) == 1 &&
           contarOperacao(otimizado, Operation::Copy) >= 3;
}

bool testarInvalidacaoAposAtribuicao() {
    ProgramaTAC programa;
    TAC main("main");
    registrarInt(main, "a");
    registrarInt(main, "b");
    registrarInt(main, "%t1");
    registrarInt(main, "%t2");

    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 10}, {}, Operand{OpType::Var, std::string("a")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 20}, {}, Operand{OpType::Var, std::string("b")}});
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 30}, {}, Operand{OpType::Var, std::string("a")}});
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t2")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t2")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");

    TacOptimizer optimizer;
    ProgramaTAC otimizado = optimizer.otimizarAvailableExpressions(programa);

    return mesmoResultado(programa, otimizado) &&
           contarOperacao(otimizado, Operation::AddInt) == 2;
}

ProgramaTAC criarProgramaDoisRamos(bool calcularNosDoisRamos) {
    ProgramaTAC programa;
    TAC main("main");
    registrarInt(main, "cond");
    registrarInt(main, "a");
    registrarInt(main, "b");
    registrarInt(main, "%t1");
    registrarInt(main, "%t2");

    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 1}, {}, Operand{OpType::Var, std::string("cond")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 7}, {}, Operand{OpType::Var, std::string("a")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 8}, {}, Operand{OpType::Var, std::string("b")}});
    main.inserir_quad({Operation::IfEq, Operand{OpType::Var, std::string("cond")}, Operand{OpType::IntConst, 0}, Operand{OpType::Label, std::string("L_else")}});
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Goto, {}, {}, Operand{OpType::Label, std::string("L_end")}});
    main.inserir_quad({Operation::Label, {}, {}, Operand{OpType::Label, std::string("L_else")}});
    if (calcularNosDoisRamos) {
        main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("b")}, Operand{OpType::Var, std::string("a")}, Operand{OpType::Temp, std::string("%t1")}});
    }
    main.inserir_quad({Operation::Label, {}, {}, Operand{OpType::Label, std::string("L_end")}});
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t2")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t2")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");
    return programa;
}

bool testarDisponibilidadeEmTodosOsRamos() {
    ProgramaTAC original = criarProgramaDoisRamos(true);
    TacOptimizer optimizer;
    ProgramaTAC otimizado = optimizer.otimizarAvailableExpressions(original);

    AvailableExpressions analise;
    ResultadoAnaliseAvailableExpressions resultado = analise.analisar(*original.buscar_funcao("main"));

    bool encontrouExpressaoNaEntradaDoJoin = false;
    for (const auto& bloco : resultado.blocos) {
        if (bloco.inicio == 8) {
            for (const auto& expr : bloco.in)
                if (expr == "a + b") encontrouExpressaoNaEntradaDoJoin = true;
        }
    }

    return encontrouExpressaoNaEntradaDoJoin &&
           mesmoResultado(original, otimizado) &&
           contarOperacao(original, Operation::AddInt) == 3 &&
           contarOperacao(otimizado, Operation::AddInt) == 2;
}

bool testarExpressaoNaoDisponivelEmTodosOsRamos() {
    ProgramaTAC original = criarProgramaDoisRamos(false);
    TacOptimizer optimizer;
    ProgramaTAC otimizado = optimizer.otimizarAvailableExpressions(original);

    AvailableExpressions analise;
    ResultadoAnaliseAvailableExpressions resultado = analise.analisar(*original.buscar_funcao("main"));

    bool expressaoAusenteNaEntradaDoJoin = true;
    for (const auto& bloco : resultado.blocos) {
        if (bloco.inicio == 7) {
            for (const auto& expr : bloco.in)
                if (expr == "a + b") expressaoAusenteNaEntradaDoJoin = false;
        }
    }

    return expressaoAusenteNaEntradaDoJoin &&
           mesmoResultado(original, otimizado) &&
           contarOperacao(otimizado, Operation::AddInt) == 2;
}


bool testarCachePreservadoEmLaco() {
    ProgramaTAC programa;
    TAC main("main");
    registrarInt(main, "a");
    registrarInt(main, "b");
    registrarInt(main, "cond");
    registrarInt(main, "%t1");
    registrarInt(main, "%t2");

    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 3}, {}, Operand{OpType::Var, std::string("a")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 4}, {}, Operand{OpType::Var, std::string("b")}});
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Label, {}, {}, Operand{OpType::Label, std::string("L_loop")}});
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t2")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 0}, {}, Operand{OpType::Var, std::string("cond")}});
    main.inserir_quad({Operation::IfEq, Operand{OpType::Var, std::string("cond")}, Operand{OpType::IntConst, 1}, Operand{OpType::Label, std::string("L_loop")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t2")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");

    TacOptimizer optimizer;
    ProgramaTAC otimizado = optimizer.otimizarAvailableExpressions(programa);

    return mesmoResultado(programa, otimizado) &&
           contarOperacao(otimizado, Operation::AddInt) == 1;
}


bool testarResultadoCacheSobrescrito() {
    ProgramaTAC programa;
    TAC main("main");
    registrarInt(main, "a");
    registrarInt(main, "b");
    registrarInt(main, "%t1");
    registrarInt(main, "%t2");

    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 5}, {}, Operand{OpType::Var, std::string("a")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 6}, {}, Operand{OpType::Var, std::string("b")}});
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 99}, {}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t2")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t2")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");

    TacOptimizer optimizer;
    ProgramaTAC otimizado = optimizer.otimizarAvailableExpressions(programa);

    return mesmoResultado(programa, otimizado) &&
           contarOperacao(otimizado, Operation::AddInt) == 2;
}

bool testarVariavelComEnderecoTomado() {
    ProgramaTAC programa;
    TAC main("main");
    registrarInt(main, "a");
    registrarInt(main, "b");
    main.registrar_simbolo("p", DataType{DataTypeKind::Int, "", 1}, SymbolType::Local);
    registrarInt(main, "%t1");
    registrarInt(main, "%t2");
    main.tornar_marcado("a");

    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 2}, {}, Operand{OpType::Var, std::string("a")}});
    main.inserir_quad({Operation::Copy, Operand{OpType::IntConst, 3}, {}, Operand{OpType::Var, std::string("b")}});
    main.inserir_quad({Operation::AddrOf, Operand{OpType::Var, std::string("a")}, {}, Operand{OpType::Var, std::string("p")}});
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t1")}});
    main.inserir_quad({Operation::Store, Operand{OpType::IntConst, 10}, {}, Operand{OpType::Var, std::string("p")}});
    main.inserir_quad({Operation::AddInt, Operand{OpType::Var, std::string("a")}, Operand{OpType::Var, std::string("b")}, Operand{OpType::Temp, std::string("%t2")}});
    main.inserir_quad({Operation::Return, Operand{OpType::Temp, std::string("%t2")}, {}, {}});

    programa.adicionar_funcao(std::move(main));
    programa.definir_entrada("main");

    TacOptimizer optimizer;
    ProgramaTAC otimizado = optimizer.otimizarAvailableExpressions(programa);

    return mesmoResultado(programa, otimizado) &&
           contarOperacao(otimizado, Operation::AddInt) == 2;
}

bool testarPipelineFonte() {
    const std::string fonte = R"(
        int main() {
            int a = 10;
            int b = 20;
            int x = a + b;
            int y = a + b;
            return y;
        }
    )";

    Lexer lexer;
    std::vector<ErroLexico> erros;
    auto tokens = lexer.tokenizar(fonte, erros);
    if (!erros.empty()) return false;

    Parser parser(std::move(tokens));
    std::unique_ptr<ProgramNode> ast = parser.parse();

    TypeChecker checker;
    checker.checar(ast.get());

    TacGenerator gerador;
    ProgramaTAC original = gerador.gerar(ast.get());

    TacOptimizer optimizer;
    ProgramaTAC otimizado = optimizer.otimizarAvailableExpressions(original);

    TacValue resultadoOriginal = executar(original);
    TacValue resultadoOtimizado = executar(otimizado);

    return resultadoOriginal == resultadoOtimizado &&
           std::holds_alternative<int>(resultadoOtimizado) &&
           std::get<int>(resultadoOtimizado) == 30 &&
           contarOperacao(original, Operation::AddInt) >
               contarOperacao(otimizado, Operation::AddInt);
}

} // namespace

int main() {
    std::cout << "============================================\n"
              << " TESTES DE AVAILABLE EXPRESSIONS / TAC\n"
              << "============================================\n\n";

    executarTeste("CSE linear e operandos comutativos", testarCSELinear);
    executarTeste("Invalidacao apos atribuicao", testarInvalidacaoAposAtribuicao);
    executarTeste("Expressao disponivel nos dois ramos", testarDisponibilidadeEmTodosOsRamos);
    executarTeste("Expressao ausente em um dos ramos", testarExpressaoNaoDisponivelEmTodosOsRamos);
    executarTeste("Cache de expressao preservado em laco", testarCachePreservadoEmLaco);
    executarTeste("Resultado em temporario sobrescrito", testarResultadoCacheSobrescrito);
    executarTeste("Variavel com endereco tomado", testarVariavelComEnderecoTomado);
    executarTeste("Pipeline fonte -> TAC -> TAC otimizado", testarPipelineFonte);

    std::cout << "\n============================================\n"
              << "RESULTADO: " << testesPassados << " / " << testesTotais
              << " testes passaram.\n"
              << "============================================\n";

    return testesPassados == testesTotais ? 0 : 1;
}
