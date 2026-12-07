#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <set>
#include <string>
#include <vector>

using namespace std;

// Estrutura de grafo simplificada, preservando vertices, conexoes e pesos.
class Grafo {
private:
    vector<int> vertices;
    map<pair<int, int>, double> pesos;

public:
    void adicionarVertice(int id) {
        vertices.push_back(id);
    }

    void adicionarAresta(int a, int b, double peso) {
        pesos[{min(a, b), max(a, b)}] = peso;
    }

    const vector<int>& getVertices() const {
        return vertices;
    }

    double custo(int a, int b) const {
        auto it = pesos.find({min(a, b), max(a, b)});
        return (it == pesos.end()) ? 1e9 : it->second;
    }

    const map<pair<int, int>, double>& getArestas() const {
        return pesos;
    }
};

struct Individuo {
    vector<int> rota;
    double custo = 1e18;
};

class AlgoritmoGenetico {
private:
    Grafo grafo;
    mt19937 rng{random_device{}()};
    double taxaCruzamento;
    double taxaMutacao;
    int substituicao;
    int tamanho;

    double custoRota(const vector<int>& rota) const {
        double custo = 0.0;
        for (size_t i = 0; i + 1 < rota.size(); ++i) {
            custo += grafo.custo(rota[i], rota[i + 1]);
        }
        return custo;
    }

    vector<int> rotaAleatoria() {
        vector<int> rota;
        for (int cidade : grafo.getVertices()) {
            if (cidade != 1) {
                rota.push_back(cidade);
            }
        }
        shuffle(rota.begin(), rota.end(), rng);
        rota.insert(rota.begin(), 1);
        rota.push_back(1);
        return rota;
    }

    // Selecao por roleta: custos menores correspondem a maior aptidao.
    const Individuo& roleta(const vector<Individuo>& populacao) {
        double totalAptidao = 0.0;
        for (const auto& individuo : populacao) {
            totalAptidao += 1.0 / (max(0.0, individuo.custo) + 1.0);
        }

        uniform_real_distribution<double> distribuicao(0.0, totalAptidao);
        const double alvo = distribuicao(rng);
        double acumulado = 0.0;

        for (const auto& individuo : populacao) {
            acumulado += 1.0 / (max(0.0, individuo.custo) + 1.0);
            if (acumulado >= alvo) {
                return individuo;
            }
        }
        return populacao.back();
    }

    // CX (Cycle Crossover): alterna ciclos de posicoes entre os pais.
    // O deposito (cidade 1) fica fixo; cruzamos somente a permutacao restante.
    vector<int> cx(const vector<int>& pai1, const vector<int>& pai2) {
        const size_t quantidade = pai1.size() - 2; // exclui os dois depositos
        vector<int> filho(pai1.size(), 1);
        vector<bool> cicloUsado(quantidade, false);
        vector<int> posicaoPai2(15, -1); // IDs das cidades do grafo chegam ate 14

        // Mapeia cada cidade do pai2 para sua posicao na permutacao.
        for (size_t i = 0; i < quantidade; ++i) {
            posicaoPai2[pai2[i + 1]] = static_cast<int>(i);
        }

        // Ciclos pares recebem genes do pai1; ciclos impares do pai2.
        int numeroCiclo = 0;
        for (size_t inicio = 0; inicio < quantidade; ++inicio) {
            if (cicloUsado[inicio]) {
                continue;
            }

            vector<size_t> ciclo;
            size_t pos = inicio;
            while (!cicloUsado[pos]) {
                cicloUsado[pos] = true;
                ciclo.push_back(pos);
                const int cidade = pai1[pos + 1];
                pos = static_cast<size_t>(posicaoPai2[cidade]);
            }

            const vector<int>& origemGenes = (numeroCiclo % 2 == 0) ? pai1 : pai2;
            for (size_t indice : ciclo) {
                filho[indice + 1] = origemGenes[indice + 1];
            }
            ++numeroCiclo;
        }

        filho.front() = 1;
        filho.back() = 1;
        return filho;
    }

    void mutar(vector<int>& rota) {
        if (rota.size() < 4) {
            return;
        }

        uniform_real_distribution<double> distribuicao(0.0, 1.0);
        if (distribuicao(rng) < taxaMutacao) {
            uniform_int_distribution<int> posicao(1, static_cast<int>(rota.size()) - 2);
            int a = posicao(rng);
            int b = posicao(rng);

            while (a == b) {
                b = posicao(rng);
            }
            swap(rota[a], rota[b]);
        }
    }

    int consenso(const vector<Individuo>& populacao) const {
        map<vector<int>, int> frequencias;
        for (const auto& individuo : populacao) {
            ++frequencias[individuo.rota];
        }

        int maior = 0;
        for (const auto& entrada : frequencias) {
            maior = max(maior, entrada.second);
        }
        return maior;
    }

    void exibirIndividuos(const vector<Individuo>& populacao, int quantidade) const {
        const int limite = min(quantidade, static_cast<int>(populacao.size()));
        for (int i = 0; i < limite; ++i) {
            cout << setw(4) << i + 1 << " | ";
            for (int cidade : populacao[i].rota) {
                cout << cidade << ' ';
            }
            cout << "| custo: " << fixed << setprecision(2) << populacao[i].custo << '\n';
        }
    }

    bool visualizar(const Individuo& melhor, string& erro) const {
        ofstream arquivo("melhor_rota.dot");
        if (!arquivo) {
            erro = "Nao foi possivel escrever melhor_rota.dot";
            return false;
        }

        arquivo << "graph PCV {\n"
                << "  graph [layout=neato, overlap=false, labelloc=t, "
                << "label=\"Melhor custo total: " << fixed << setprecision(2)
                << melhor.custo << "\", fontsize=20];\n"
                << "  node [shape=circle, style=filled, fillcolor=lightblue];\n";

        for (int cidade : grafo.getVertices()) {
            arquivo << "  " << cidade << ";\n";
        }

        set<pair<int, int>> arestasRota;
        for (size_t i = 0; i + 1 < melhor.rota.size(); ++i) {
            arestasRota.insert({min(melhor.rota[i], melhor.rota[i + 1]),
                                max(melhor.rota[i], melhor.rota[i + 1])});
        }

        for (const auto& aresta : grafo.getArestas()) {
            const bool destaque = arestasRota.count(aresta.first) > 0;
            arquivo << "  " << aresta.first.first << " -- " << aresta.first.second
                    << " [label=\"" << aresta.second << "\", color="
                    << (destaque ? "red" : "gray") << ", penwidth="
                    << (destaque ? 3 : 1) << "];\n";
        }

        arquivo << "  1 [fillcolor=gold];\n}\n";
        arquivo.close();

        const int retorno = system("dot -Tpng melhor_rota.dot -o melhor_rota.png");
        if (retorno != 0) {
            erro = "Graphviz nao encontrado ou falhou. DOT salvo como melhor_rota.dot";
            return false;
        }

        erro.clear();
        return true;
    }

    bool rotaVisitaTodasEComecaTerminaNoDeposito(const vector<int>& rota) const {
        const auto& vertices = grafo.getVertices();
        if (rota.size() != vertices.size() + 1 || rota.front() != 1 || rota.back() != 1) {
            return false;
        }
        set<int> visitadas;
        for (size_t i = 1; i + 1 < rota.size(); ++i) {
            if (!visitadas.insert(rota[i]).second || rota[i] == 1) {
                return false;
            }
        }
        return visitadas.size() == vertices.size() - 1 &&
               all_of(vertices.begin(), vertices.end(), [&](int cidade) {
                   return cidade == 1 || visitadas.count(cidade) == 1;
               });
    }

    void mostrarResumoGeracao(const vector<Individuo>& populacao, int geracao) const {
        cout << "\n===== GERACAO " << geracao
             << " | melhor custo: " << populacao.front().custo << " =====\n";
        cout << "Deseja visualizar os individuos e seus custos desta geracao?\n"
             << "  0 - Nao mostrar\n"
             << "  1 - Mostrar os 10 melhores\n"
             << "  2 - Mostrar os 20 melhores\n"
             << "  3 - Mostrar toda a populacao\n"
             << "Opcao: ";

        int opcao = 0;
        cin >> opcao;
        if (opcao == 1) {
            exibirIndividuos(populacao, 10);
        } else if (opcao == 2) {
            exibirIndividuos(populacao, 20);
        } else if (opcao == 3) {
            exibirIndividuos(populacao, static_cast<int>(populacao.size()));
        }
    }

    vector<Individuo> gerarProximaGeracao(const vector<Individuo>& populacao) {
        const int quantidadeNovos = max(1, (tamanho * substituicao) / 100);
        const int quantidadeElite = max(1, tamanho - quantidadeNovos);
        vector<Individuo> novaPopulacao;

        // Elitismo: preserva os melhores individuos da geracao atual.
        for (int i = 0; i < quantidadeElite && i < static_cast<int>(populacao.size()); ++i) {
            novaPopulacao.push_back(populacao[i]);
        }

        uniform_real_distribution<double> distribuicao(0.0, 1.0);
        while (static_cast<int>(novaPopulacao.size()) < tamanho) {
            const Individuo& pai1 = roleta(populacao);
            const Individuo& pai2 = roleta(populacao);
            vector<int> rotaFilho = pai1.rota;

            if (distribuicao(rng) < taxaCruzamento) {
                rotaFilho = cx(pai1.rota, pai2.rota);
            }

            mutar(rotaFilho);
            novaPopulacao.push_back({rotaFilho, custoRota(rotaFilho)});
        }

        sort(novaPopulacao.begin(), novaPopulacao.end(),
             [](const Individuo& a, const Individuo& b) {
                 return a.custo < b.custo;
             });
        return novaPopulacao;
    }

public:
    AlgoritmoGenetico(Grafo g, int populacao, double cruzamento, double mutacao,
                       int percentualSubstituicao)
        : grafo(g), taxaCruzamento(cruzamento), taxaMutacao(mutacao),
          substituicao(percentualSubstituicao), tamanho(populacao) {}

    void executar() {
        if (tamanho < 100) {
            cout << "A populacao deve possuir pelo menos 100 individuos.\n";
            return;
        }

        vector<Individuo> populacao;
        // Toda a populacao inicial e aleatoria, conforme o enunciado.
        for (int i = 0; i < tamanho; ++i) {
            vector<int> rota = rotaAleatoria();
            populacao.push_back({rota, custoRota(rota)});
        }

        sort(populacao.begin(), populacao.end(),
             [](const Individuo& a, const Individuo& b) {
                 return a.custo < b.custo;
             });

        int geracao = 0;
        int limiteGeracoes = 50;
        bool convergiu = false;

        // O acompanhamento e a pergunta de exibicao ocorrem em TODA geracao.
        while (geracao < limiteGeracoes && !convergiu) {
            mostrarResumoGeracao(populacao, geracao);
            populacao = gerarProximaGeracao(populacao);
            ++geracao;
            convergiu = consenso(populacao) >= static_cast<int>(ceil(0.8 * tamanho));
        }

        if (!convergiu) {
            cout << "\n50 geracoes executadas sem convergencia de 80%."
                 << " Deseja executar mais 20 geracoes? (s/n): ";
            char resposta;
            cin >> resposta;

            if (resposta == 's' || resposta == 'S') {
                limiteGeracoes += 20;
                while (geracao < limiteGeracoes && !convergiu) {
                    mostrarResumoGeracao(populacao, geracao);
                    populacao = gerarProximaGeracao(populacao);
                    ++geracao;
                    convergiu = consenso(populacao) >= static_cast<int>(ceil(0.8 * tamanho));
                }
            }
        }

        const Individuo melhor = populacao.front();
        const bool rotaEstruturalmenteValida =
            rotaVisitaTodasEComecaTerminaNoDeposito(melhor.rota);
        cout << "\n=== RESULTADO ===\nMelhor rota: ";
        for (int cidade : melhor.rota) {
            cout << cidade << " -> ";
        }
        cout << "\nCusto: " << fixed << setprecision(2) << melhor.custo
             << "\nVisita todas as cidades e retorna ao nodo 1: "
             << (rotaEstruturalmenteValida ? "sim" : "NAO - ERRO NA ROTA")
             << "\nGeracoes executadas: " << geracao
             << "\nConvergencia 80%: " << (convergiu ? "sim" : "nao") << '\n';

        string erro;
        if (visualizar(melhor, erro)) {
            cout << "Visualizacao criada: melhor_rota.png (rota em vermelho).\n";
        } else {
            cout << erro << '\n';
        }
    }
};

Grafo criarGrafoProblema() {
    Grafo grafo;
    for (int cidade : {1, 2, 3, 4, 8, 9, 10, 12, 13, 14}) {
        grafo.adicionarVertice(cidade);
    }

    // Pesos e arestas transcritos da figura do enunciado (pagina 1).
    grafo.adicionarAresta(1, 2, 20);
    grafo.adicionarAresta(1, 8, 29);
    grafo.adicionarAresta(1, 12, 29);
    grafo.adicionarAresta(1, 13, 37);
    grafo.adicionarAresta(2, 3, 25);
    grafo.adicionarAresta(2, 8, 28);
    grafo.adicionarAresta(2, 12, 39);
    grafo.adicionarAresta(3, 4, 25);
    grafo.adicionarAresta(3, 8, 30);
    grafo.adicionarAresta(3, 13, 54);
    grafo.adicionarAresta(4, 9, 23);
    grafo.adicionarAresta(4, 10, 33);
    grafo.adicionarAresta(4, 14, 56);
    grafo.adicionarAresta(8, 12, 25);
    grafo.adicionarAresta(8, 13, 22);
    grafo.adicionarAresta(9, 10, 26);
    grafo.adicionarAresta(9, 13, 34);
    grafo.adicionarAresta(9, 14, 32);
    grafo.adicionarAresta(10, 14, 30);
    grafo.adicionarAresta(12, 13, 27);
    grafo.adicionarAresta(13, 14, 24);
    return grafo;
}

int main() {
    cout << "=== PCV - Algoritmo Genetico / CX / Roleta ===\n";

    int populacao, substituicao;
    double cruzamento, mutacao;

    cout << "Tamanho da populacao (minimo 100): ";
    cin >> populacao;
    populacao = max(100, populacao);

    cout << "Percentual da populacao a substituir por geracao (1-100): ";
    cin >> substituicao;
    substituicao = max(1, min(100, substituicao));

    cout << "Taxa de cruzamento (60 a 80, em %): ";
    cin >> cruzamento;
    cruzamento = max(60.0, min(80.0, cruzamento)) / 100.0;

    cout << "Taxa de mutacao (0.5 a 1, em %): ";
    cin >> mutacao;
    mutacao = max(0.5, min(1.0, mutacao)) / 100.0;

    AlgoritmoGenetico algoritmo(criarGrafoProblema(), populacao, cruzamento,
                                mutacao, substituicao);
    algoritmo.executar();
    return 0;
}
