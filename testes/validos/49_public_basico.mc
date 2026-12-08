class Pessoa {
public:
    int idade;

    void definirIdade(int valor) {
        idade = valor;
    }

    int obterIdade() {
        return idade;
    }
};

int main() {
    Pessoa p;

    p.idade = 20;
    p.definirIdade(25);

    if (p.obterIdade() != 25) {
        int erro = 1 / 0;
    }

    return 0;
}