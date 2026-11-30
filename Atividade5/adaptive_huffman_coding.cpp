#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <memory>
#include <iomanip>
#include <algorithm>
#include <cctype>
#include <sstream>

using namespace std;

// Valores especiais do campo "simbolo"
const int SIMBOLO_INTERNO = -1;  // nó interno (não guarda caractere)
const int SIMBOLO_NYT     = -2;  // nó NYT (símbolo ainda não transmitido)

// ----------------------------------------------------------------------------
// Nó da árvore de Huffman adaptativa
// ----------------------------------------------------------------------------
struct No {
    int simbolo;  // >= 0: caractere da folha | -1: interno | -2: NYT
    int peso;     // quantas vezes o símbolo (ou a subárvore) apareceu
    int ordem;    // numeração implícita: maior na raiz, cai da direita p/ esquerda
    No* pai;
    No* esq;      // bit 0
    No* dir;      // bit 1

    No(int sim, int p, int ord, No* parent = nullptr)
        : simbolo(sim), peso(p), ordem(ord), pai(parent), esq(nullptr), dir(nullptr) {}

    bool eh_folha() const { return esq == nullptr && dir == nullptr; }
};

// ----------------------------------------------------------------------------
// Árvore de Huffman adaptativa (usada tanto para codificar quanto decodificar)
// ----------------------------------------------------------------------------
class ArvoreHuffmanAdaptativa {
private:
    // Parâmetros do código fixo: m = 2^e + r, com 0 <= r < 2^e
    int m;  // tamanho do alfabeto (26 para a-z, 256 para qualquer byte)
    int e;
    int r;
    bool apenas_minusculas;

    No* raiz;
    No* nyt;                                  // NYT atual
    unordered_map<unsigned char, No*> folhas; // acesso rápido à folha de cada símbolo
    vector<unique_ptr<No>> nos_alocados;      // dono da memória de todos os nós

    No* criar_no(int sim, int peso, int ordem, No* pai = nullptr) {
        nos_alocados.push_back(make_unique<No>(sim, peso, ordem, pai));
        return nos_alocados.back().get();
    }

    // Converte "valor" para binário com exatamente "bits" dígitos (ex.: 3,5 -> "00011")
    string para_binario(int valor, int bits) const {
        string res(bits, '0');
        for (int i = bits - 1; i >= 0; i--) {
            res[i] = (valor & 1) ? '1' : '0';
            valor >>= 1;
        }
        return res;
    }

    // Caminho da raiz até o nó: sobe pelos pais anotando 0 (esq) / 1 (dir)
    // e inverte no final, pois foi montado de baixo para cima.
    string obter_caminho(No* alvo) const {
        string caminho;
        No* atual = alvo;
        while (atual != nullptr && atual->pai != nullptr) {
            caminho += (atual->pai->esq == atual) ? '0' : '1';
            atual = atual->pai;
        }
        reverse(caminho.begin(), caminho.end());
        return caminho;
    }

    // Índice k (base 1) do símbolo no alfabeto: 'a'=1 ... 'z'=26, ou byte+1
    int indice_do_simbolo(unsigned char c) const {
        return apenas_minusculas ? (c - 'a' + 1) : (static_cast<int>(c) + 1);
    }

    // Código fixo (GeeksforGeeks):
    //   se 1 <= k <= 2r  -> (k - 1)     em e+1 bits
    //   senão            -> (k - r - 1) em e   bits
    // Ex.: m=26 (e=4, r=10): 'a' (k=1) -> 00000 ; 'v' (k=22) -> 1011
    string obter_codigo_fixo(unsigned char c) const {
        int k = indice_do_simbolo(c);
        if (k <= 2 * r) {
            return para_binario(k - 1, e + 1);
        }
        return para_binario(k - r - 1, e);
    }

    // Verifica se "a" é ancestral de "b" (não podemos trocar um nó com seu ancestral)
    bool eh_ancestral(No* a, No* b) const {
        for (No* p = b->pai; p != nullptr; p = p->pai) {
            if (p == a) return true;
        }
        return false;
    }

    // Troca dois nós de lugar na árvore (com suas subárvores inteiras).
    // A "ordem" também é trocada, pois ela pertence à POSIÇÃO, não ao nó.
    void trocar_nos(No* a, No* b) {
        if (a == b || a->pai == nullptr || b->pai == nullptr) return;
        if (eh_ancestral(a, b) || eh_ancestral(b, a)) return;

        No* pai_a = a->pai;
        No* pai_b = b->pai;
        bool a_esq = (pai_a->esq == a);
        bool b_esq = (pai_b->esq == b);

        if (a_esq) pai_a->esq = b; else pai_a->dir = b;
        if (b_esq) pai_b->esq = a; else pai_b->dir = a;

        a->pai = pai_b;
        b->pai = pai_a;
        swap(a->ordem, b->ordem);
    }

    // Líder do bloco: entre os nós com o MESMO peso, o de maior "ordem"
    // (ignorando ancestrais do próprio nó, que não podem ser trocados).
    No* encontrar_lider_do_bloco(No* no) const {
        No* lider = no;
        for (const auto& ptr : nos_alocados) {
            No* cand = ptr.get();
            if (cand->peso == no->peso &&
                cand->ordem > lider->ordem &&
                !eh_ancestral(cand, no)) {
                lider = cand;
            }
        }
        return lider;
    }

    // Atualização da árvore (passo central do algoritmo), da folha até a raiz:
    //   1. Se o nó não é o líder do seu bloco, troca de lugar com o líder.
    //   2. Incrementa o peso do nó.
    //   3. Sobe para o pai e repete.
    // Isso mantém a propriedade de irmão: quem tem mais peso fica mais acima.
    void atualizar_arvore(No* folha) {
        No* atual = folha;
        while (atual != nullptr) {
            No* lider = encontrar_lider_do_bloco(atual);
            if (lider != atual) {
                trocar_nos(atual, lider);
            }
            atual->peso++;
            atual = atual->pai;
        }
    }

    // Primeira ocorrência de um símbolo: o NYT "dá à luz" dois filhos.
    //   - O NYT antigo vira nó interno (mantém a sua ordem).
    //   - Filho esquerdo (0): novo NYT       (ordem - 2)
    //   - Filho direito  (1): folha do símbolo (ordem - 1)
    // Depois atualiza os pesos a partir da nova folha.
    void inserir_simbolo(unsigned char c) {
        No* pai = nyt;
        int ord = pai->ordem;

        No* nova_folha = criar_no(c, 0, ord - 1, pai);
        No* novo_nyt   = criar_no(SIMBOLO_NYT, 0, ord - 2, pai);

        pai->simbolo = SIMBOLO_INTERNO;
        pai->esq = novo_nyt;
        pai->dir = nova_folha;

        nyt = novo_nyt;
        folhas[c] = nova_folha;

        atualizar_arvore(nova_folha);
    }

    // Mostra um byte de forma legível na tabela (espaço e acentos UTF-8 em hexa)
    static string simbolo_visivel(unsigned char c) {
        if (c == ' ') return "' '";
        if (c < 32 || c >= 127) {
            ostringstream os;
            os << "0x" << uppercase << hex << setw(2) << setfill('0') << static_cast<int>(c);
            return os.str();
        }
        return string(1, static_cast<char>(c));
    }

public:
    // modo_26_letras = true  -> alfabeto a-z (m = 26 = 2^4 + 10), igual ao GfG
    // modo_26_letras = false -> qualquer byte  (m = 256 = 2^8 + 0)
    explicit ArvoreHuffmanAdaptativa(bool modo_26_letras)
        : apenas_minusculas(modo_26_letras) {
        if (apenas_minusculas) {
            m = 26;  e = 4; r = 10;
        } else {
            m = 256; e = 8; r = 0;
        }
        // A árvore começa só com o NYT, numerado com 2m - 1 (ex.: 51 para m=26)
        raiz = criar_no(SIMBOLO_NYT, 0, 2 * m - 1, nullptr);
        nyt = raiz;
    }

    // ------------------------------------------------------------------------
    // CODIFICAÇÃO: para cada símbolo, emite o código e atualiza a árvore
    // ------------------------------------------------------------------------
    string codificar(const string& texto, bool exibir_tabela) {
        string fluxo_bits;

        if (exibir_tabela) {
            cout << "\n" << left << setw(10) << "Simbolo"
                 << setw(14) << "Status"
                 << setw(18) << "Codigo Emitido"
                 << "Bits Acum.\n";
            cout << string(54, '-') << "\n";
        }

        for (unsigned char c : texto) {
            string codigo_simbolo;
            string status;

            if (folhas.find(c) == folhas.end()) {
                // Símbolo novo: caminho até o NYT + código fixo do símbolo.
                // (Na 1ª letra o NYT é a raiz, então o caminho é vazio.)
                codigo_simbolo = obter_caminho(nyt) + obter_codigo_fixo(c);
                status = "Novo (NYT)";
                inserir_simbolo(c);
            } else {
                // Símbolo já visto: basta o caminho até a sua folha.
                codigo_simbolo = obter_caminho(folhas[c]);
                status = "Existente";
                atualizar_arvore(folhas[c]);
            }

            fluxo_bits += codigo_simbolo;

            if (exibir_tabela) {
                cout << left << setw(10) << simbolo_visivel(c)
                     << setw(14) << status
                     << setw(18) << codigo_simbolo
                     << fluxo_bits.size() << "\n";
            }
        }

        return fluxo_bits;
    }

    // ------------------------------------------------------------------------
    // DECODIFICAÇÃO: percorre a árvore bit a bit e a atualiza igual ao
    // codificador. Retorna false (e preenche "erro") se a sequência for
    // inválida ou estiver incompleta, em vez de gerar caracteres lixo.
    // ------------------------------------------------------------------------
    bool decodificar(const string& bits, string& texto_saida, string& erro) {
        texto_saida.clear();
        size_t pos = 0;

        // Lê um bit da entrada; falha se acabou ou se não for '0'/'1'
        auto ler_bit = [&](int& bit) -> bool {
            if (pos >= bits.size()) return false;
            char b = bits[pos++];
            if (b != '0' && b != '1') return false;
            bit = b - '0';
            return true;
        };

        while (pos < bits.size()) {
            // 1. Desce da raiz até chegar numa folha (símbolo ou NYT)
            No* atual = raiz;
            while (!atual->eh_folha()) {
                int bit;
                if (!ler_bit(bit)) {
                    erro = "sequencia de bits incompleta ou invalida (posicao " +
                           to_string(pos) + ")";
                    return false;
                }
                atual = (bit == 0) ? atual->esq : atual->dir;
            }

            if (atual == nyt) {
                // 2a. Chegou no NYT: vem um símbolo novo em código fixo.
                //     Lê e bits; se o valor for < r, o código tem e+1 bits.
                int val_e = 0, bit;
                for (int i = 0; i < e; i++) {
                    if (!ler_bit(bit)) {
                        erro = "codigo fixo incompleto apos o NYT";
                        return false;
                    }
                    val_e = (val_e << 1) | bit;
                }

                int k;
                if (val_e < r) {
                    if (!ler_bit(bit)) {
                        erro = "codigo fixo incompleto apos o NYT";
                        return false;
                    }
                    k = ((val_e << 1) | bit) + 1;   // (k-1) estava em e+1 bits
                } else {
                    k = val_e + r + 1;              // (k-r-1) estava em e bits
                }

                if (k < 1 || k > m) {
                    erro = "indice de simbolo fora do alfabeto (k = " + to_string(k) + ")";
                    return false;
                }

                unsigned char c = apenas_minusculas
                    ? static_cast<unsigned char>('a' + k - 1)
                    : static_cast<unsigned char>(k - 1);

                texto_saida += static_cast<char>(c);
                inserir_simbolo(c);
            } else {
                // 2b. Chegou numa folha conhecida: emite o símbolo
                unsigned char c = static_cast<unsigned char>(atual->simbolo);
                texto_saida += static_cast<char>(c);
                atualizar_arvore(atual);
            }
        }

        return true;
    }
};

// ============================================================================
// Funções auxiliares
// ============================================================================

// Mensagem vazia = nenhum caractere ou apenas espaços/tabs/quebras de linha
bool mensagem_vazia(const string& texto) {
    return all_of(texto.begin(), texto.end(),
                  [](unsigned char c) { return isspace(c) != 0; });
}

// Se o texto só tem letras 'a'-'z', usa o alfabeto de 26 letras (igual ao GfG).
// Caso contrário (maiúsculas, espaços, acentos...), usa os 256 bytes.
bool eh_alfabeto_26(const string& texto) {
    for (unsigned char c : texto) {
        if (c < 'a' || c > 'z') return false;
    }
    return true;
}

/**
 * Função pedida na Parte 1: adaptive_huffman(texto)
 * Recebe uma string e retorna a sequência de bits comprimida.
 * Se a mensagem estiver vazia, avisa o usuário e retorna "".
 */
string adaptive_huffman(const string& texto, bool exibir_tabela = true) {
    if (mensagem_vazia(texto)) {
        cout << "Mensagem vazia\n";
        return "";
    }
    ArvoreHuffmanAdaptativa arvore(eh_alfabeto_26(texto));
    return arvore.codificar(texto, exibir_tabela);
}

/**
 * Descomprime os bits gerados por adaptive_huffman (usada para validar
 * que a compressão é sem perdas). Deve usar o mesmo alfabeto da compressão.
 */
bool adaptive_huffman_descomprimir(const string& bits, bool modo_26,
                                   string& texto, string& erro) {
    texto.clear();
    if (bits.empty()) {
        erro = "nenhum bit para descomprimir";
        return false;
    }
    ArvoreHuffmanAdaptativa arvore(modo_26);
    return arvore.decodificar(bits, texto, erro);
}

// Comprime, descomprime e confere se o resultado é igual à entrada
void executar_teste(const string& entrada, bool mostrar_tabela) {
    cout << "====================================================\n";
    cout << "Entrada: \"" << entrada << "\"\n";

    bool modo_26 = eh_alfabeto_26(entrada);
    cout << "Alfabeto: " << (modo_26 ? "m=26 (a-z, modelo GeeksforGeeks)"
                                     : "m=256 (qualquer byte/ASCII)") << "\n";

    string comprimido = adaptive_huffman(entrada, mostrar_tabela);

    string descomprimido, erro;
    bool ok = adaptive_huffman_descomprimir(comprimido, modo_26, descomprimido, erro);

    size_t bits_originais = entrada.size() * 8;  // 8 bits por caractere
    cout << "\nBits comprimidos: " << comprimido << "\n";
    if (ok) {
        cout << "Descomprimido:    \"" << descomprimido << "\"\n";
    } else {
        cout << "Descomprimido:    ERRO - " << erro << "\n";
    }
    cout << "Integridade:      " << (ok && entrada == descomprimido ? "OK (Sem perdas)" : "ERRO") << "\n";
    cout << "Taxa:             " << bits_originais << " bits -> " << comprimido.size()
         << " bits (" << fixed << setprecision(1)
         << 100.0 * comprimido.size() / bits_originais << "% do original)\n";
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