
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <filesystem>
#include <variant>

#ifndef TAC_TESTES_DIR
#define TAC_TESTES_DIR "testes/tac_interpreter/casos"
#endif

#include "../../lexer/lexer.hpp"
#include "../../parser/parser.hpp"
#include "../../typechecker/typechecker.hpp"
#include "../../tac_generator/tac_generator.hpp"
#include "../../tac_interpreter/tac_interpreter.hpp"

namespace fs = std::filesystem;

enum class Expectativa {
    Valido,
    ErroRuntime
};

const Lexer& obterLexer() {
    static Lexer lexer;
    return lexer;
}

bool lerArquivo(const fs::path& caminho, std::string& conteudo) {
    std::ifstream arquivo(caminho);

    if (!arquivo.is_open()) {
        std::cerr << "[ERRO] Nao foi possivel abrir: " << caminho << '\n';
        return false;
    }

    std::ostringstream buffer;
    buffer << arquivo.rdbuf();
    conteudo = buffer.str();

    return true;
}

bool lerResultadoEsperado(const fs::path& caminho, int& resultado) {
    std::ifstream arquivo(caminho);

    if (!arquivo.is_open()) {
        std::cerr << "[ERRO] Arquivo de resultado esperado ausente: " << caminho << '\n';
        return false;
    }

    arquivo >> resultado;

    if (arquivo.fail()) {
        std::cerr << "[ERRO] Resultado esperado invalido em: " << caminho << '\n';
        return false;
    }

    return true;
}

bool testarArquivo(const fs::path& caminho, Expectativa expectativa) {
    std::cout << "[TESTE] " << caminho.filename().string() << '\n';
    std::string fonte;

    if (!lerArquivo(caminho, fonte)) {
        return false;
    }

    // 1. Analise lexica
    std::vector<ErroLexico> errosLexicos;

    std::vector<Token> tokens = obterLexer().tokenizar(fonte, errosLexicos);

    if (!errosLexicos.empty()) {
        std::cerr << "[FAIL] Erro lexico inesperado.\n";
        for (const auto& erro : errosLexicos) {
            std::cerr << "  Linha " << erro.posicao.linha << ", coluna " << erro.posicao.coluna << ": " << erro.trecho << '\n';
        }

        return false;
    }

    try {
        // 2. Analise sintatica
        Parser parser(std::move(tokens));
        std::unique_ptr<ProgramNode> ast = parser.parse();

        // 3. Analise semantica
        TypeChecker checker;
        checker.checar(ast.get());

        // 4. Geracao de codigo TAC
        TacGenerator gerador;
        ProgramaTAC programa = gerador.gerar(ast.get());

        // 5. Interpretacao TAC
        TacInterpreter interpretador;

        if (expectativa == Expectativa::ErroRuntime) {
            try {
                interpretador.executar(programa);
                std::cerr << "[FAIL] O programa terminou normalmente, " << "mas deveria gerar um erro de runtime.\n";

                return false;
            }
            catch (const TacRuntimeException& erro) {
                std::cout << "[ OK ] Erro de runtime esperado: " << erro.what() << '\n';
                return true;
            }
        }

        //Caso valido: compara o retorno de main com o esperado
        fs::path caminhoEsperado = caminho;
        caminhoEsperado.replace_extension(".expected");

        int resultadoEsperado = 0;

        if (!lerResultadoEsperado(caminhoEsperado, resultadoEsperado)) {
            return false;
        }

        TacValue resultado = interpretador.executar(programa);

        if (!std::holds_alternative<int>(resultado)) {
            std::cerr << "[FAIL] main nao retornou um valor inteiro.\n";
            return false;
        }

        int resultadoObtido = std::get<int>(resultado);

        if (resultadoObtido != resultadoEsperado) {
            std::cerr << "[FAIL] Resultado incorreto. Esperado: " << resultadoEsperado << ", obtido: " << resultadoObtido << '\n';

            return false;
        }

        std::cout << "[ OK ] Resultado correto: " << resultadoObtido << '\n';

        return true;
    }
    catch (const ParserException& erro) {
        std::cerr << "[FAIL] Erro sintatico inesperado: " << erro.what() << '\n';
        return false;
    }
    catch (const TacRuntimeException& erro) {
        if (expectativa == Expectativa::ErroRuntime) {
            std::cout << "[ OK ] Erro de runtime esperado: " << erro.what() << '\n';
            return true;
        }

        std::cerr << "[FAIL] Erro de runtime inesperado: " << erro.what() << '\n';
        return false;
    }
    catch (const std::exception& erro) {
        std::cerr << "[FAIL] Falha inesperada no pipeline: " << erro.what() << '\n';
        return false;
    }
}

int executarPasta(const fs::path& pasta, Expectativa expectativa, int& total) {
    if (!fs::exists(pasta)) {
        std::cerr << "[ERRO] Pasta nao encontrada: " << pasta << '\n';
        return 0;
    }

    int aprovados = 0;

    for (const auto& entrada : fs::directory_iterator(pasta)) {
        if (!entrada.is_regular_file() || entrada.path().extension() != ".mc") {
            continue;
        }

        ++total;

        if (testarArquivo(entrada.path(), expectativa)) {
            ++aprovados;
        }

        std::cout << '\n';
    }

    return aprovados;
}

int main() {
    const fs::path pastaBase = TAC_TESTES_DIR;

    const fs::path pastaValidos = pastaBase / "validos";

    const fs::path pastaInvalidosRuntime = pastaBase / "invalidos_runtime";

    int total = 0;
    int aprovados = 0;

    std::cout
        << "==================================================\n"
        << "       TESTES DE INTEGRACAO DO INTERPRETADOR TAC\n"
        << "==================================================\n\n";

    std::cout << "--- Programas validos ---\n";

    aprovados += executarPasta(pastaValidos, Expectativa::Valido, total);

    std::cout << "--- Erros de runtime esperados ---\n";

    aprovados += executarPasta(pastaInvalidosRuntime, Expectativa::ErroRuntime, total);

    std::cout
        << "==================================================\n"
        << "RESULTADO FINAL: "
        << aprovados << " / " << total
        << " testes bem-sucedidos.\n"
        << "==================================================\n";

    return (aprovados == total && total > 0) ? 0 : 1;
}
