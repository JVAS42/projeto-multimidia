#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <sstream>

using namespace std;

const int BITS_POR_CODIGO  = 12;
const int TAMANHO_MAX_DICT = 1 << BITS_POR_CODIGO;  // 4096 códigos (0 a 4095)

// ----------------------------------------------------------------------------
// Funções auxiliares
// ----------------------------------------------------------------------------

// Mensagem vazia = nenhum caractere ou apenas espaços/tabs/quebras de linha
bool mensagem_vazia(const string& texto) {
    return all_of(texto.begin(), texto.end(),
                  [](unsigned char c) { return isspace(c) != 0; });
}

// Deixa uma sequência legível na tabela (bytes de acento UTF-8 em hexa)
string texto_visivel(const string& s) {
    ostringstream os;
    for (unsigned char c : s) {
        if (c < 32 || c >= 127) {
            os << "\\x" << uppercase << hex << setw(2) << setfill('0') << static_cast<int>(c);
        } else {
            os << static_cast<char>(c);
        }
    }
    return os.str();
}

// ============================================================================
// COMPRESSÃO
//   P = sequência atual, C = próximo caractere
//   - Se P + C já está no dicionário: P = P + C (continua crescendo)
//   - Senão: emite o código de P, adiciona P + C ao dicionário e faz P = C
//   - No fim, emite o código do P que sobrou
// ============================================================================
vector<int> lzw(const string& texto, bool exibir_tabela = true) {
    vector<int> codigos_saida;

    if (mensagem_vazia(texto)) {
        cout << "Mensagem vazia\n";
        return codigos_saida;
    }

    // 1. Dicionário inicial: cada byte (0 a 255) é o seu próprio código
    unordered_map<string, int> dicionario;
    for (int i = 0; i <= 255; i++) {
        dicionario[string(1, static_cast<char>(i))] = i;
    }
    int proximo_codigo = 256;  // primeiro código livre para sequências novas

    if (exibir_tabela) {
        cout << "\n" << left << setw(14) << "String(P)"
             << setw(10) << "Saida"
             << setw(16) << "Adicao (P+C)"
             << "Codigo\n";
        cout << string(48, '-') << "\n";
    }

    // 2. P começa com o primeiro caractere
    string p(1, texto[0]);

    // 3. Lê os caracteres seguintes, um por vez
    for (size_t i = 1; i < texto.length(); i++) {
        char c = texto[i];
        string pc = p + c;

        if (dicionario.count(pc)) {
            // P + C já é conhecido: tenta casar uma sequência ainda maior
            p = pc;
        } else {
            // P + C é novo: envia o código de P ...
            int codigo_p = dicionario[p];
            codigos_saida.push_back(codigo_p);

            // ... e registra P + C (se ainda houver espaço no dicionário)
            string codigo_novo = "(cheio)";
            if (proximo_codigo < TAMANHO_MAX_DICT) {
                codigo_novo = to_string(proximo_codigo);
                dicionario[pc] = proximo_codigo++;
            }

            if (exibir_tabela) {
                cout << left << setw(14) << texto_visivel(p)
                     << setw(10) << codigo_p
                     << setw(16) << texto_visivel(pc)
                     << codigo_novo << "\n";
            }

            p = string(1, c);  // recomeça a partir de C
        }
    }

    // 4. Envia o código do último P que ficou pendente
    int codigo_final = dicionario[p];
    codigos_saida.push_back(codigo_final);

    if (exibir_tabela) {
        cout << left << setw(14) << texto_visivel(p)
             << setw(10) << codigo_final
             << setw(16) << "-"
             << "-\n";
    }

    return codigos_saida;
}

// ============================================================================
// DESCOMPRESSÃO (usada para validar que não houve perda)
//   O dicionário é reconstruído "um passo atrasado" em relação ao compressor:
//   ao ler um código, adiciona ao dicionário (anterior + 1º caractere do atual).
//
//   Caso especial: o código recebido ainda não existe (é exatamente o próximo
//   que seria criado). Acontece em padrões como "ABABA": a sequência é
//   (anterior + 1º caractere do anterior).
//
//   Retorna false (e preenche "erro") se aparecer um código impossível.
// ============================================================================
bool lzw_descomprimir(const vector<int>& codigos, string& resultado, string& erro) {
    resultado.clear();
    if (codigos.empty()) {
        erro = "nenhum codigo para descomprimir";
        return false;
    }

    // Mesmo dicionário inicial do compressor, mas no sentido código -> texto
    vector<string> dicionario;
    dicionario.reserve(TAMANHO_MAX_DICT);
    for (int i = 0; i <= 255; i++) {
        dicionario.push_back(string(1, static_cast<char>(i)));
    }

    // O primeiro código sempre é um caractere simples (0 a 255)
    int antigo = codigos[0];
    if (antigo < 0 || antigo > 255) {
        erro = "primeiro codigo invalido (" + to_string(antigo) + ")";
        return false;
    }
    resultado = dicionario[antigo];

    for (size_t i = 1; i < codigos.size(); i++) {
        int novo = codigos[i];
        string s;

        if (novo >= 0 && novo < static_cast<int>(dicionario.size())) {
            s = dicionario[novo];                                // código conhecido
        } else if (novo == static_cast<int>(dicionario.size()) &&
                   dicionario.size() < static_cast<size_t>(TAMANHO_MAX_DICT)) {
            s = dicionario[antigo] + dicionario[antigo][0];      // caso especial
        } else {
            erro = "codigo invalido (" + to_string(novo) + ") na posicao " + to_string(i);
            return false;
        }

        resultado += s;

        // Mesma entrada que o compressor criou no passo anterior
        if (dicionario.size() < static_cast<size_t>(TAMANHO_MAX_DICT)) {
            dicionario.push_back(dicionario[antigo] + s[0]);
        }
        antigo = novo;
    }

    return true;
}

// Comprime, descomprime e confere se o resultado é igual à entrada
void executar_teste(const string& entrada, bool mostrar_tabela) {
    cout << "============================================\n";
    cout << "Entrada: \"" << entrada << "\"\n";

    vector<int> comprimido = lzw(entrada, mostrar_tabela);

    cout << "\nCodigos: ";
    for (size_t i = 0; i < comprimido.size(); i++) {
        cout << comprimido[i] << (i + 1 < comprimido.size() ? " " : "");
    }
    cout << "\n";

    string descomprimido, erro;
    bool ok = lzw_descomprimir(comprimido, descomprimido, erro);
    if (ok) {
        cout << "Descomprimido: \"" << descomprimido << "\"\n";
    } else {
        cout << "Descomprimido: ERRO - " << erro << "\n";
    }
    cout << "Status: " << (ok && entrada == descomprimido ? "OK (Sem perdas)" : "ERRO") << "\n";

    // Original: 8 bits por caractere | Comprimido: 12 bits por código
    size_t bits_originais   = entrada.size() * 8;
    size_t bits_comprimidos = comprimido.size() * BITS_POR_CODIGO;
    cout << "Taxa: " << bits_originais << " bits -> " << bits_comprimidos
         << " bits (" << comprimido.size() << " codigos de " << BITS_POR_CODIGO
         << " bits, " << fixed << setprecision(1)
         << 100.0 * bits_comprimidos / bits_originais << "% do original)\n";
    cout.unsetf(ios::fixed);
}

// ============================================================================
// Programa principal: lê uma mensagem, comprime e valida.
// Se a mensagem estiver vazia, informa e encerra.
// ============================================================================
int main() {
    cout << "Digite a mensagem: ";

    string mensagem;
    if (!getline(cin, mensagem)) mensagem.clear();  // nada recebido (Ctrl+D / Ctrl+Z)

    if (mensagem_vazia(mensagem)) {
        cout << "Mensagem vazia\n";
        return 0;
    }

    cout << "\n";
    executar_teste(mensagem, true);
    return 0;
}