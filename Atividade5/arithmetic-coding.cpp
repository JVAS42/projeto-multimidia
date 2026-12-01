#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <iomanip>

using namespace std;

// Estrutura que armazena as informações de cada símbolo da tabela.
// prob: probabilidade do símbolo.
// range_low: limite inferior do intervalo.
// range_high: limite superior do intervalo.
struct SimboloInfo {
    char caractere;
    long double prob;
    long double range_low;
    long double range_high;
};

// Cria e retorna um símbolo com suas respectivas informações.
SimboloInfo criar_simbolo(char c, long double p, long double low, long double high) {
    SimboloInfo s;
    s.caractere = c;
    s.prob = p;
    s.range_low = low;
    s.range_high = high;
    return s;
}

/**
 * Cria a tabela fixa de probabilidades utilizada pelo algoritmo.
 * Cada símbolo possui uma probabilidade e um intervalo acumulado.
 *
 * A soma das probabilidades deve ser igual a 1.
 * O símbolo '$' representa o fim da mensagem (EOF).
 */
vector<SimboloInfo> obter_tabela_fixa() {
    vector<SimboloInfo> tabela;

    tabela.push_back(criar_simbolo('A', 0.20L, 0.00L, 0.20L));
    tabela.push_back(criar_simbolo('B', 0.10L, 0.20L, 0.30L));
    tabela.push_back(criar_simbolo('C', 0.20L, 0.30L, 0.50L));
    tabela.push_back(criar_simbolo('D', 0.05L, 0.50L, 0.55L));
    tabela.push_back(criar_simbolo('E', 0.30L, 0.55L, 0.85L));
    tabela.push_back(criar_simbolo('F', 0.05L, 0.85L, 0.90L));
    tabela.push_back(criar_simbolo('$', 0.10L, 0.90L, 1.00L));

    return tabela;
}

/**
 * Valida a mensagem informada pelo usuário.
 *
 * Verifica:
 * - Se a mensagem não está vazia.
 * - Se os caracteres pertencem à tabela fixa.
 * - Se o terminador '$', quando utilizado, está no final.
 * - Se a mensagem não contém somente o terminador.
 */
bool validar_entrada(const string& texto, string& mensagem_erro) {

    if (texto.empty()) {
        mensagem_erro = "Erro: a entrada esta vazia.";
        return false;
    }

    if (texto == "$") {
        mensagem_erro = "Erro: a mensagem nao pode conter apenas o terminador '$'.";
        return false;
    }

    for (size_t i = 0; i < texto.size(); i++) {
        char c = texto[i];

        // Verifica se o caractere pertence ao alfabeto permitido.
        bool valido = (c >= 'A' && c <= 'F') || (c == '$');

        if (!valido) {
            mensagem_erro = "Erro: o caractere '" + string(1, c) +
                "' nao pertence a tabela fixa. Use apenas: A, B, C, D, E, F e $.";
            return false;
        }

        // O terminador '$' só pode aparecer na última posição.
        if (c == '$' && i != texto.size() - 1) {
            mensagem_erro = "Erro: o terminador '$' so pode aparecer no final.";
            return false;
        }
    }

    return true;
}

/**
 * Converte uma fração binária para seu valor decimal.
 *
 * Exemplo:
 * 0.0101 em binário = 0.3125 em decimal.
 *
 * Cada bit representa uma potência negativa de 2:
 * 1/2, 1/4, 1/8, 1/16...
 */
long double binary_fraction_to_decimal(const string& codigo_binario) {

    long double valor = 0.0L;
    long double peso = 0.5L;

    size_t inicio = 0;

    // Ignora o prefixo "0.", caso esteja presente.
    if (codigo_binario.size() >= 2 &&
        codigo_binario[0] == '0' &&
        codigo_binario[1] == '.') {
        inicio = 2;
    }

    // Calcula o valor decimal correspondente aos bits.
    for (size_t i = inicio; i < codigo_binario.size(); i++) {

        if (codigo_binario[i] == '1') {
            valor += peso;
        }

        // Cada posição seguinte possui metade do peso anterior.
        peso *= 0.5L;
    }

    return valor;
}

/**
 * Gera a representação binária do intervalo final.
 *
 * O objetivo é encontrar um número binário que pertença
 * ao intervalo [low, high).
 *
 * O código binário encontrado representa a mensagem inteira.
 */
string gerar_codeword_binario(long double low, long double high) {

    string bits = "";

    // Valor decimal representado pelos bits gerados.
    long double valor_code = 0.0L;

    // Peso inicial do primeiro bit após a vírgula binária.
    long double peso_bit = 0.5L;

    // Tenta encontrar uma representação dentro do intervalo.
    for (int k = 0; k < 64; k++) {

        long double tentativa = valor_code + peso_bit;

        // Verifica se adicionar o bit 1 mantém o valor abaixo do limite superior.
        if (tentativa < high) {
            valor_code = tentativa;
            bits += '1';
        } else {
            // Caso contrário, adiciona o bit 0.
            bits += '0';
        }

        // Verifica se o valor encontrado pertence ao intervalo final.
        if (valor_code >= low && valor_code < high) {
            return "0." + bits;
        }

        // Avança para a próxima posição binária.
        peso_bit *= 0.5L;
    }

    // Retorna vazio caso não encontre um código dentro do limite de precisão.
    return "";
}

/**
 * Função principal da codificação aritmética.
 *
 * Recebe a mensagem e transforma toda a sequência em um único
 * intervalo numérico, progressivamente reduzido.
 */
string arithmetic_coding(const string& texto, bool exibir_tabela = true) {

    string erro;

    // Valida a mensagem antes de iniciar a codificação.
    if (!validar_entrada(texto, erro)) {
        cerr << erro << "\n";
        return "";
    }

    // Obtém a tabela de probabilidades.
    vector<SimboloInfo> tabela = obter_tabela_fixa();

    // Cria um mapa para localizar rapidamente cada símbolo na tabela.
    map<char, size_t> indice;

    for (size_t i = 0; i < tabela.size(); i++) {
        indice[tabela[i].caractere] = i;
    }

    // Exibe a tabela fixa de probabilidades, quando solicitado.
    if (exibir_tabela) {

        cout << "\n--- Tabela Fixa de Probabilidades ---\n";

        cout << left << setw(10) << "Simbolo"
             << setw(12) << "Prob"
             << setw(14) << "Range_low"
             << "Range_high\n";

        cout << string(48, '-') << "\n";

        cout << fixed << setprecision(2);

        for (size_t i = 0; i < tabela.size(); i++) {
            cout << left << setw(10) << tabela[i].caractere
                 << setw(12) << tabela[i].prob
                 << setw(14) << tabela[i].range_low
                 << tabela[i].range_high << "\n";
        }

        cout << "\n--- Arithmetic Coding Encoder ---\n";

        cout << left << setw(10) << "Simbolo"
             << setw(16) << "low"
             << setw(16) << "high"
             << "range\n";

        cout << string(54, '-') << "\n";
    }

    // Intervalo inicial: representa todos os símbolos possíveis.
    long double low = 0.0L;
    long double high = 1.0L;
    long double range = 1.0L;

    if (exibir_tabela) {

        cout << fixed << setprecision(6);

        cout << left << setw(10) << "Inicial"
             << setw(16) << low
             << setw(16) << high
             << range << "\n";
    }

    // Processa cada símbolo da mensagem.
    for (size_t idx = 0; idx < texto.size(); idx++) {

        char symbol = texto[idx];

        // Recupera a probabilidade e o intervalo do símbolo atual.
        const SimboloInfo& s = tabela[indice[symbol]];

        // Guarda o limite inferior anterior.
        long double old_low = low;

        // Calcula os novos limites do intervalo.
        low = old_low + range * s.range_low;
        high = old_low + range * s.range_high;

        // Calcula o tamanho do novo intervalo.
        range = high - low;

        // Exibe a evolução do intervalo a cada símbolo processado.
        if (exibir_tabela) {

            cout << left << setw(10) << symbol
                 << setw(16) << low
                 << setw(16) << high
                 << range << "\n";
        }
    }

    // Exibe o intervalo final após processar toda a mensagem.
    if (exibir_tabela) {

        cout << "\nIntervalo final: [" << fixed << setprecision(6)
             << low << " ; " << high << ")\n";
    }

    // Gera um código binário pertencente ao intervalo final.
    return gerar_codeword_binario(low, high);
}

/**
 * Decodificação aritmética.
 *
 * Recebe o código binário e recupera a mensagem original.
 *
 * A decodificação utiliza a mesma tabela de probabilidades
 * utilizada durante a codificação.
 *
 * Se existir '$', a leitura termina ao encontrar o terminador.
 * Caso contrário, utiliza a quantidade de símbolos informada.
 */
string arithmetic_decoding(const string& codigo_binario,
                           bool possui_terminador,
                           size_t qtd_simbolos) {

    if (codigo_binario.empty()) return "";

    vector<SimboloInfo> tabela = obter_tabela_fixa();

    // Converte o código binário para um valor decimal.
    long double value = binary_fraction_to_decimal(codigo_binario);

    string resultado = "";
    char s = '\0';

    if (possui_terminador) {

        int guarda = 0;

        // Continua decodificando até encontrar o símbolo '$'.
        do {

            bool encontrou = false;

            // Localiza em qual intervalo o valor está.
            for (size_t i = 0; i < tabela.size(); i++) {

                if (value >= tabela[i].range_low &&
                    value < tabela[i].range_high) {

                    s = tabela[i].caractere;
                    resultado += s;

                    // Recupera o intervalo correspondente ao símbolo.
                    long double low = tabela[i].range_low;
                    long double high = tabela[i].range_high;

                    long double range = high - low;

                    // Normaliza o valor para continuar a decodificação.
                    value = (value - low) / range;

                    encontrou = true;
                    break;
                }
            }

            // Interrompe caso não encontre um intervalo válido
            // ou ultrapasse o limite de segurança.
            if (!encontrou || ++guarda > 1000) break;

        } while (s != '$');

    } else {

        // Sem terminador, decodifica a quantidade conhecida de símbolos.
        for (size_t passo = 0; passo < qtd_simbolos; passo++) {

            for (size_t i = 0; i < tabela.size(); i++) {

                if (value >= tabela[i].range_low &&
                    value < tabela[i].range_high) {

                    s = tabela[i].caractere;
                    resultado += s;

                    long double low = tabela[i].range_low;
                    long double high = tabela[i].range_high;

                    long double range = high - low;

                    // Normaliza o valor para identificar o próximo símbolo.
                    value = (value - low) / range;

                    break;
                }
            }
        }
    }

    return resultado;
}

/**
 * Executa um teste completo de codificação e decodificação.
 *
 * Exibe:
 * - Mensagem original.
 * - Código binário gerado.
 * - Valor decimal do código.
 * - Mensagem decodificada.
 * - Resultado da verificação de integridade.
 */
void executar_teste(const string& entrada, bool mostrar_tabela) {

    cout << "======================================================\n";
    cout << "Entrada: \"" << entrada << "\"\n";

    string erro;

    // Verifica a validade da entrada.
    if (!validar_entrada(entrada, erro)) {
        cout << erro << "\n";
        return;
    }

    // Realiza a codificação aritmética.
    string codeword = arithmetic_coding(entrada, mostrar_tabela);

    // Verifica se foi possível gerar o código.
    if (codeword.empty()) {
        cout << "Erro: nao foi possivel gerar o codigo binario.\n";
        return;
    }

    // Converte o código gerado para decimal.
    long double valor_decimal = binary_fraction_to_decimal(codeword);

    // Verifica se a mensagem possui o terminador '$'.
    bool tem_eof = (entrada[entrada.size() - 1] == '$');

    // Decodifica o código binário para recuperar a mensagem.
    string decodificado = arithmetic_decoding(
        codeword, tem_eof, entrada.size()
    );

    // Calcula a quantidade de bits gerados.
    size_t bits_gerados = codeword.size() - 2;

    cout << "Codigo binario gerado: " << codeword
         << "_2 (" << bits_gerados << " bits)\n";

    cout << "Valor decimal:         "
         << fixed << setprecision(8) << valor_decimal << "\n";

    cout << "Decodificado:          \"" << decodificado << "\"\n";

    if (!tem_eof) {
        cout << "Aviso: Entrada sem terminador '$' (decodificada pelo tamanho).\n";
    }

    // Compara a mensagem original com a mensagem recuperada.
    if (entrada == decodificado) {
        cout << "Integridade: OK (Sem perdas)\n";
    } else {
        cout << "Integridade: ERRO (As mensagens sao diferentes)\n";
    }
}

/**
 * Função principal do programa.
 *
 * Recebe a mensagem digitada pelo usuário e inicia
 * o processo de codificação, decodificação e verificação.
 */
int main() {

    string entrada_usuario;

    cout << "Digite a mensagem para comprimir: ";

    // Lê toda a linha digitada pelo usuário.
    getline(cin, entrada_usuario);

    // Impede a execução com uma mensagem vazia.
    if (entrada_usuario.empty()) {
        cout << "Erro: a mensagem nao pode estar vazia.\n";
        return 1;
    }

    // Executa o processo completo.
    executar_teste(entrada_usuario, true);

    return 0;
}
