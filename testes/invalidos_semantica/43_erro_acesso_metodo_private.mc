class Calculadora {
private:
    int somar(int a, int b) {
        return a + b;
    }
};

int main() {
    Calculadora c;

    int resultado = c.somar(10, 20);

    return 0;
}