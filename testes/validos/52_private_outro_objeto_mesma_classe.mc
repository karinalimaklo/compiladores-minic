class Pessoa {
private:
    int idade;

public:
    void definir(int valor) {
        idade = valor;
    }

    int comparar(Pessoa outra) {
        return outra.idade;
    }
};

int main() {
    Pessoa a;
    Pessoa b;

    a.definir(20);
    b.definir(40);

    if (a.comparar(b) != 40) {
        int erro = 1 / 0;
    }

    return 0;
}