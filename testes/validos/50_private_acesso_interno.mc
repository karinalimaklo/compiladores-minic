class Conta {
private:
    int saldo;

public:
    void depositar(int valor) {
        saldo = saldo + valor;
    }

    int consultar() {
        return saldo;
    }
};

int main() {
    Conta c;

    c.depositar(100);
    c.depositar(50);

    if (c.consultar() != 150) {
        int erro = 1 / 0;
    }

    return 0;
}