int valor;
int resultado;
float taxa;
string curso;
char conceito;

int main();
int soma(int x, int y);
int exibir(string msg, char nota);

begin
    main();
end

int main()
begin
    read valor;
    taxa = 3.14;
    curso = "Computacao";
    conceito = 'A';

    if (valor == 10)
    begin
        write "Entrada dez";
    end
    else
    begin
        write "Outra entrada";
    end

    while (valor < 15)
    begin
        valor = valor + 1;
    end

    resultado = soma(valor, 20);
    write " | valor=";
    write valor;
    write " | soma=";
    write resultado;
    write " | taxa=";
    write taxa;
    write " | ";
    exibir(curso, conceito);

    return 0;
end

int soma(int x, int y)
begin
    return x + y;
end

int exibir(string msg, char nota)
begin
    write msg;
    write "/";
    write nota;
    return 0;
end