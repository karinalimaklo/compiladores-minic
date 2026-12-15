#include "../../lexer/lexer.hpp"
#include "../../parser/parser.hpp"
#include "../../typechecker/typechecker.hpp"
#include "../../tac_generator/tac_generator.hpp"
#include "../../tac_optimizer/tac_optimizer.hpp"
#include "../../tac_interpreter/tac_interpreter.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>
#include <variant>

#ifndef TAC_OPTIMIZER_TESTES_DIR
#define TAC_OPTIMIZER_TESTES_DIR "testes/tac_interpreter/casos"
#endif

namespace fs = std::filesystem;

bool lerFonte(const fs::path& caminho, std::string& fonte) {
    std::ifstream arquivo(caminho);
    if (!arquivo) return false;
    std::ostringstream buffer;
    buffer << arquivo.rdbuf();
    fonte = buffer.str();
    return true;
}

ProgramaTAC compilarParaTAC(const std::string& fonte) {
    Lexer lexer;
    std::vector<ErroLexico> erros;
    auto tokens = lexer.tokenizar(fonte, erros);
    if (!erros.empty())
        throw std::runtime_error("Erro lexico durante teste de equivalencia.");

    Parser parser(std::move(tokens));
    std::unique_ptr<ProgramNode> ast = parser.parse();

    TypeChecker checker;
    checker.checar(ast.get());

    TacGenerator gerador;
    return gerador.gerar(ast.get());
}

TacValue executar(const ProgramaTAC& programa) {
    TacInterpreter interpretador;
    return interpretador.executar(programa);
}

bool testarArquivo(const fs::path& caminho, bool deveFalhar) {
    std::string fonte;
    if (!lerFonte(caminho, fonte)) {
        std::cerr << "[FAIL] Nao foi possivel ler " << caminho << '\n';
        return false;
    }

    try {
        ProgramaTAC original = compilarParaTAC(fonte);
        TacOptimizer optimizer;
        ProgramaTAC otimizado = optimizer.otimizarAvailableExpressions(original);

        try {
            TacValue resultadoOriginal = executar(original);
            if (deveFalhar) {
                std::cerr << "[FAIL] " << caminho.filename()
                          << ": TAC original deveria falhar em runtime.\n";
                return false;
            }

            TacValue resultadoOtimizado = executar(otimizado);
            if (resultadoOriginal != resultadoOtimizado) {
                std::cerr << "[FAIL] " << caminho.filename()
                          << ": resultados diferentes entre TAC original e otimizado.\n";
                return false;
            }

            std::cout << "[ OK ] " << caminho.filename()
                      << ": resultado preservado.\n";
            return true;
        } catch (const TacRuntimeException& erroOriginal) {
            if (!deveFalhar) {
                std::cerr << "[FAIL] " << caminho.filename()
                          << ": erro inesperado no TAC original: " << erroOriginal.what() << '\n';
                return false;
            }

            try {
                (void)executar(otimizado);
                std::cerr << "[FAIL] " << caminho.filename()
                          << ": TAC otimizado nao reproduziu o erro de runtime.\n";
                return false;
            } catch (const TacRuntimeException&) {
                std::cout << "[ OK ] " << caminho.filename()
                          << ": erro de runtime preservado.\n";
                return true;
            }
        }
    } catch (const std::exception& erro) {
        std::cerr << "[FAIL] " << caminho.filename()
                  << ": falha no pipeline: " << erro.what() << '\n';
        return false;
    }
}

int executarPasta(const fs::path& pasta, bool deveFalhar, int& total) {
    if (!fs::exists(pasta)) {
        std::cerr << "[ERRO] Pasta nao encontrada: " << pasta << '\n';
        return 0;
    }

    int aprovados = 0;
    for (const auto& entrada : fs::directory_iterator(pasta)) {
        if (!entrada.is_regular_file() || entrada.path().extension() != ".mc")
            continue;
        ++total;
        if (testarArquivo(entrada.path(), deveFalhar)) ++aprovados;
    }
    return aprovados;
}

int main() {
    const fs::path base = TAC_OPTIMIZER_TESTES_DIR;
    int total = 0;
    int aprovados = 0;

    std::cout << "==================================================\n"
              << " EQUIVALENCIA: TAC ORIGINAL x TAC OTIMIZADO\n"
              << "==================================================\n\n";

    aprovados += executarPasta(base / "validos", false, total);
    aprovados += executarPasta(base / "invalidos_runtime", true, total);

    std::cout << "\n==================================================\n"
              << "RESULTADO: " << aprovados << " / " << total << " testes.\n"
              << "==================================================\n";

    return total > 0 && aprovados == total ? 0 : 1;
}
