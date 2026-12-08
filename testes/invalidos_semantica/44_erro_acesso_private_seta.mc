class Pessoa {
private:
    int idade;
};

int main() {
    Pessoa p;
    Pessoa* ptr = &p;

    ptr->idade = 20;

    return 0;
}