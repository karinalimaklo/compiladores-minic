int somar(int a, int b) {
    return a + b;
}

int multiplicar(int a, int b) {
    return a * b;
}

int main() {
    return somar(multiplicar(3, 4), somar(5, 8));
}