class Calculadora {
private:
    int somar(int a, int b) {
        return a + b;
    }

public:
    int calcular() {
        return somar(10, 20);
    }
};

int main() {
    Calculadora c;

    if (c.calcular() != 30) {
        int erro = 1 / 0;
    }

    return 0;
}