#include <iostream>
#include <string>
#include <vector>
#include <map>
#include <iomanip>

using namespace std;

struct SimboloInfo {
    char caractere;
    long double prob;
    long double range_low;
    long double range_high;
};

SimboloInfo criar_simbolo(char c, long double p, long double low, long double high) {
    SimboloInfo s;
    s.caractere = c;
    s.prob = p;
    s.range_low = low;
    s.range_high = high;
    return s;
}

/**
 * Tabela fixa de probabilidades definida nos slides (A, B, C, D, E, F e $).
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
 * Valida se a entrada contem apenas simbolos da tabela fixa {A, B, C, D, E, F, $}.
 */
bool validar_entrada(const string& texto, string& mensagem_erro) {
    if (texto.empty()) {
        mensagem_erro = "Erro: a entrada esta vazia.";
        return false;
    }

    for (size_t i = 0; i < texto.size(); i++) {
        char c = texto[i];
        bool valido = (c >= 'A' && c <= 'F') || (c == '$');

        if (!valido) {
            mensagem_erro = "Erro: o caractere '" + string(1, c) +
                            "' nao pertence a tabela fixa. Use apenas: A, B, C, D, E, F e $.";
            return false;
        }

        if (c == '$' && i + 1 < texto.size()) {
            mensagem_erro = "Erro: o terminador '$' (EOF) so pode aparecer no final da mensagem.";
            return false;
        }
    }

    return true;
}

/**
 * Converte fracao binaria ("0.01010101") para decimal — value(code).
 */
long double binary_fraction_to_decimal(const string& codigo_binario) {
    long double valor = 0.0L;
    long double peso = 0.5L;

    size_t inicio = 0;
    if (codigo_binario.size() >= 2 && codigo_binario[0] == '0' && codigo_binario[1] == '.') {
        inicio = 2;
    }

    for (size_t i = inicio; i < codigo_binario.size(); i++) {
        if (codigo_binario[i] == '1') {
            valor += peso;
        }
        peso *= 0.5L;
    }

    return valor;
}

/**
 * Generating Codeword for Encoder (Slide 46).
 */
string gerar_codeword_binario(long double low, long double high) {
    string bits = "";
    long double valor_code = 0.0L;
    long double peso_bit = 0.5L;
    int k = 1;

    while (valor_code < low && k <= 64) {
        long double tentativa = valor_code + peso_bit;

        if (tentativa >= high) {
            bits += '0';
        } else {
            bits += '1';
            valor_code = tentativa;
        }

        peso_bit *= 0.5L;
        k++;
    }

    if (bits.empty()) {
        bits = "0";
    }

    return "0." + bits;
}

/**
 * Funcao principal exigida na Parte 3: arithmetic_coding(texto)
 */
string arithmetic_coding(const string& texto, bool exibir_tabela = true) {
    string erro;
    if (!validar_entrada(texto, erro)) {
        cerr << erro << "\n";
        return "";
    }

    vector<SimboloInfo> tabela = obter_tabela_fixa();
    map<char, size_t> indice;
    for (size_t i = 0; i < tabela.size(); i++) {
        indice[tabela[i].caractere] = i;
    }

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

    for (size_t idx = 0; idx < texto.size(); idx++) {
        char symbol = texto[idx];
        const SimboloInfo& s = tabela[indice[symbol]];

        long double old_low = low;
        low  = old_low + range * s.range_low;
        high = old_low + range * s.range_high;
        range = high - low;

        if (exibir_tabela) {
            cout << left << setw(10) << symbol
                 << setw(16) << low
                 << setw(16) << high
                 << range << "\n";
        }
    }

    if (exibir_tabela) {
        cout << "\nIntervalo final: [" << fixed << setprecision(6)
             << low << " ; " << high << ")\n";
    }

    return gerar_codeword_binario(low, high);
}

/**
 * Arithmetic Coding Decoder (Slide 47)
 */
string arithmetic_decoding(const string& codigo_binario, bool possui_terminador, size_t qtd_simbolos) {
    if (codigo_binario.empty()) return "";

    vector<SimboloInfo> tabela = obter_tabela_fixa();
    long double value = binary_fraction_to_decimal(codigo_binario);
    string resultado = "";
    char s = '\0';

    if (possui_terminador) {
        int guarda = 0;
        do {
            bool encontrou = false;
            for (size_t i = 0; i < tabela.size(); i++) {
                if (value >= tabela[i].range_low && value < tabela[i].range_high) {
                    s = tabela[i].caractere;
                    resultado += s;

                    long double low = tabela[i].range_low;
                    long double high = tabela[i].range_high;
                    long double range = high - low;
                    value = (value - low) / range;

                    encontrou = true;
                    break;
                }
            }
            if (!encontrou || ++guarda > 1000) break;
        } while (s != '$');
    } else {
        for (size_t passo = 0; passo < qtd_simbolos; passo++) {
            for (size_t i = 0; i < tabela.size(); i++) {
                if (value >= tabela[i].range_low && value < tabela[i].range_high) {
                    s = tabela[i].caractere;
                    resultado += s;

                    long double low = tabela[i].range_low;
                    long double high = tabela[i].range_high;
                    long double range = high - low;
                    value = (value - low) / range;
                    break;
                }
            }
        }
    }

    return resultado;
}

void executar_teste(const string& entrada, bool mostrar_tabela) {
    cout << "======================================================\n";
    cout << "Entrada: \"" << entrada << "\"\n";

    string erro;
    if (!validar_entrada(entrada, erro)) {
        cout << erro << "\n";
        return;
    }

    string codeword = arithmetic_coding(entrada, mostrar_tabela);
    long double valor_decimal = binary_fraction_to_decimal(codeword);
    bool tem_eof = (entrada[entrada.size() - 1] == '$');
    string decodificado = arithmetic_decoding(codeword, tem_eof, entrada.size());

    size_t bits_gerados = (codeword.size() > 2) ? (codeword.size() - 2) : 0;

    cout << "Codigo binario gerado: " << codeword << "_2 (" << bits_gerados << " bits)\n";
    cout << "Valor decimal:         " << fixed << setprecision(8) << valor_decimal << "\n";
    cout << "Decodificado:          \"" << decodificado << "\"\n";
    if (!tem_eof) {
        cout << "Aviso:                 Entrada sem terminador '$' (decodificada pelo tamanho).\n";
    }
    cout << "Integridade:           " << (entrada == decodificado ? "OK (Sem perdas)" : "ERRO") << "\n";
}

int main() {
    string entrada_usuario;

    cout << "Digite a sequencia usando apenas {A, B, C, D, E, F, $} (ou Enter para testar CAEE$): ";
    getline(cin, entrada_usuario);

    if (!entrada_usuario.empty()) {
        cout << "\n";
        executar_teste(entrada_usuario, true);
    } else {
        cout << "\n[Executando exemplo padrao do slide: CAEE$]\n\n";
        executar_teste("CAEE$", true);
    }

    return 0;
}