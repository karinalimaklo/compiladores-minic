class Pessoa {
private:
    int idade;

public:
    void definir(int valor) {
        idade = valor;
    }

    int obter() {
        return idade;
    }
};

int main() {
    Pessoa p;
    Pessoa* ptr = &p;

    ptr->definir(35);

    if (ptr->obter() != 35) {
        int erro = 1 / 0;
    }

    return 0;
}