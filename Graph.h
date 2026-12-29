#pragma once
#include <vector>
using namespace std;

class Graph {
public:
    int n;                   // number of vertices (exams)
    vector<vector<int>> adj; // adjacency matrix: adj[a][b] = 1 means a and b conflict

    Graph(int size) {
        n = size;
        adj = vector<vector<int>>(n, vector<int>(n, 0));
    }

    void addEdge(int a, int b) {
        adj[a][b] = 1;
        adj[b][a] = 1;
    }

    // number of neighbours of vertex v
    int degree(int v) {
        int count = 0;
        for (int i = 0; i < n; i++) {
            count += adj[v][i];
        }
        return count;
    }

    // Greedy coloring: visit the vertices in the given order and give each one
    // the smallest color that none of its neighbours already has.
    // Returns the color of every vertex (color = time slot).
    vector<int> greedyColoring(vector<int> order) {
        vector<int> color(n, -1);

        for (int k = 0; k < order.size(); k++) {
            int v = order[k];

            // mark the colors used by the neighbours
            vector<bool> used(n, false);
            for (int u = 0; u < n; u++) {
                if (adj[v][u] == 1 && color[u] != -1) {
                    used[color[u]] = true;
                }
            }

            // pick the first free color
            int c = 0;
            while (used[c]) {
                c++;
            }
            color[v] = c;
        }
        return color;
    }
};
