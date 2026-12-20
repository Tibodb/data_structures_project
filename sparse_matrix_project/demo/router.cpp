#include <iostream>
#include <iomanip>
#include <random>
#include <utility>
#include <vector>
#include "sparse_matrix/sparse_matrix.hpp"

using Edge = std::pair<std::size_t, std::size_t>;
const std::size_t MAX_NODES = 12;

// Vaste verbindingen: elke router k hangt aan een router met een lager nummer.
std::vector<Edge> makeEdges()
{
    std::mt19937 rng(42);
    std::vector<Edge> edges;
    for (std::size_t k = 1; k < MAX_NODES; ++k)
    {
        std::uniform_int_distribution<std::size_t> pick(0, k - 1);
        std::size_t parent = pick(rng);
        edges.push_back({parent, k});                 // verplichte verbinding

        if (k >= 3 && rng() % 3 == 0)                 // soms een extra verbinding
        {
            std::size_t other = pick(rng);
            if (other != parent) edges.push_back({other, k});
        }
    }
    return edges;
}

SparseMatrix<int> buildNetwork(std::size_t n, const std::vector<Edge>& edges)
{
    SparseMatrix<int> adj(n, n);
    for (const auto& [a, b] : edges)
        if (b < n)                                    // alleen routers die meedoen
        {
            adj(a, b) = 1;
            adj(b, a) = 1;                            // verbinding werkt in twee richtingen
        }
    return adj;
}

void printNetwork(const SparseMatrix<int>& adj)
{
    std::cout << "    ";
    for (std::size_t j = 0; j < adj.columns(); ++j)
        std::cout << std::setw(3) << char('A' + j);
    std::cout << '\n';

    for (std::size_t i = 0; i < adj.rows(); ++i)
    {
        std::cout << std::setw(3) << char('A' + i) << ' ';
        for (std::size_t j = 0; j < adj.columns(); ++j)
            std::cout << std::setw(3) << (adj(i, j) ? "1" : ".");
        std::cout << '\n';
    }

    std::cout << "\nBuren:\n";
    for (std::size_t i = 0; i < adj.rows(); ++i)
    {
        std::cout << "  " << char('A' + i) << ":";
        for (std::size_t j = 0; j < adj.columns(); ++j)
            if (adj(i, j)) std::cout << ' ' << char('A' + j);
        std::cout << '\n';
    }
}

std::vector<std::vector<int>> distances(const SparseMatrix<int>& adj)
{
    const std::size_t n = adj.rows();
    std::vector<std::vector<int>> dist(n, std::vector<int>(n, -1));
    for (std::size_t i = 0; i < n; ++i) dist[i][i] = 0;

    SparseMatrix<int> walks = adj;                       // routes van precies 1 stap

    for (std::size_t k = 1; k < n; ++k)
    {
        const SparseMatrix<int>& w = walks;              // const: lezen maakt niets aan
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j)
                if (dist[i][j] == -1 && w(i, j) != 0)
                    dist[i][j] = static_cast<int>(k);    // eerste keer bereikbaar

        const SparseMatrix<int> product = walks * adj;   // routes van k+1 stappen

        SparseMatrix<int> next(n, n);                    // terug naar 0/1, geen overflow
        for (std::size_t i = 0; i < n; ++i)
            for (std::size_t j = 0; j < n; ++j)
                if (product(i, j) != 0) next(i, j) = 1;
        walks = next;
    }
    return dist;
}

void printRoutingTable(const SparseMatrix<int>& adj, std::size_t src)
{
    const auto dist = distances(adj);
    const std::size_t n = adj.rows();

    std::cout << "\nRoutingtabel van router " << char('A' + src) << ":\n";
    std::cout << "  bestemming  stappen  volgende router\n";

    for (std::size_t dest = 0; dest < n; ++dest)
    {
        if (dest == src) continue;
        const int d = dist[src][dest];

        char hop = '?';
        for (std::size_t m = 0; m < n; ++m)              // zoek de buur die 1 stap dichterbij is
            if (adj(src, m) != 0 && dist[m][dest] == d - 1)
            {
                hop = char('A' + m);
                break;
            }

        std::cout << "      " << char('A' + dest) << "          " << d
                  << "          " << hop << '\n';
    }
}

int main()
{
    const auto edges = makeEdges();
    std::size_t n = 4;
    std::size_t src = 0;

    while (true)
    {
        if (src >= n) src = 0;                           // bronrouter bestaat niet meer
        auto adj = buildNetwork(n, edges);

        std::cout << "\n=== " << n << " routers  [";
        for (std::size_t i = 0; i < MAX_NODES; ++i) std::cout << (i < n ? '#' : '-');
        std::cout << "] ===\n";
        printNetwork(adj);
        printRoutingTable(adj, src);

        std::cout << "\n+ groter, - kleiner, s bronrouter kiezen, q stoppen: ";
        char key;
        if (!(std::cin >> key) || key == 'q') break;
        if (key == '+' && n < MAX_NODES) ++n;
        if (key == '-' && n > 2) --n;
        if (key == 's')
        {
            char letter;
            std::cout << "Letter van de router: ";
            std::cin >> letter;
            if (letter >= 'A' && letter < char('A' + n)) src = letter - 'A';
        }
    }
}