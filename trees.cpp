#include <cstdio>
#include <cerrno>
#include <algorithm>
#include <iostream>
#include <utility>
#include <ext/pb_ds/assoc_container.hpp>
#include <cstring>
#include <fstream>
#include <cstdint>

using namespace std;
using namespace __gnu_pbds;

// os patterns terminam com uma sequência longa de zeros, então a hash
// identidade com máscara nos bits baixos gera muitas colisões
struct splitmix64 {
	size_t operator()(uint64_t x) const {
		x += 0x9e3779b97f4a7c15ULL;
		x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
		x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
		return x ^ (x >> 31);
	}
};

template <class K, class V>
using ht = gp_hash_table
<K, V, splitmix64, equal_to<K>,
direct_mask_range_hashing<>,
linear_probe_fn<>,
hash_standard_resize_policy<
hash_exponential_size_policy<>,
hash_load_check_resize_trigger
<>, true>>;

const int N = 30;

// número de árvores não rotuladas com n vértices (OEIS A000055)
const uint64_t expected_trees[] = {
	1, 1, 1, 1, 2, 3, 6, 11, 23, 47, 106, 235, 551, 1301, 3159, 7741, 19320,
	48629, 123867, 317955, 823065, 2144505, 5623756, 14828074, 39299897
};

int lv[N][N], lv_sz[N];
int n, sub[N], deg[N], adj[N][N], par[N], sub_lv_sz[N][N], sub_sz[N], nsub[N];
int lev[N], pos[N], max_depth[N];
ht<uint64_t, null_type> trees;

struct Pat {
	uint64_t val;
	int len;
	bool operator<(const Pat& o) const { return val < o.val; }
};

Pat pat[N];

uint64_t treePat();
Pat combine(Pat [], int);
bool prunning(int, int [], int [], int&);
void backtrack(int, int, int);

// ordena os patterns dos filhos e os concatena entre 1 e 0
Pat combine(Pat s[], int len) {
	sort(s, s + len);
	uint64_t repr = 1;
	int bits = 1;
	for(int k = 0; k < len; ++k) {
		repr = (repr << s[k].len) | s[k].val;
		bits += s[k].len;
	}
	return {repr << 1, bits + 1};
}

// a raiz (n - 1) sempre é um centro, pois para descer de nível são necessárias
// ao menos duas subárvores da raiz no nível atual
uint64_t treePat() {
	Pat s[N];
	int root = n - 1, H = 0;
	while(H + 1 < N && lv_sz[H + 1]) ++H;

	for(int i = H; i >= 1; --i) {
		for(int k = 0; k < lv_sz[i]; ++k) {
			int v = lv[i][k], len = 0;
			for(int j = 1; j < deg[v]; ++j) s[len++] = pat[adj[v][j]];
			pat[v] = combine(s, len);
		}
	}

	int len = 0;
	for(int j = 0; j < deg[root]; ++j) s[len++] = pat[adj[root][j]];
	uint64_t S1 = combine(s, len).val, S2 = 0;

	// os filhos da raiz estão em ordem não crescente de altura (poda),
	// a árvore é bicentral sse as duas mais altas diferem em 1
	int c2 = adj[root][0];
	if(max_depth[c2] == max_depth[adj[root][1]] + 1) {
		len = 0;
		for(int j = 1; j < deg[root]; ++j) s[len++] = pat[adj[root][j]];
		Pat R = combine(s, len);
		len = 0;
		for(int j = 1; j < deg[c2]; ++j) s[len++] = pat[adj[c2][j]];
		s[len++] = R;
		S2 = combine(s, len).val;
	}

	return max(S1, S2);
}

// atualiza max_depth após inserir v e verifica a restrição de altura entre irmãos
// apenas nos vértices cujo max_depth mudou (v e a cadeia de primeiros filhos acima dele)
bool prunning(int v, int changed[], int old[], int& nchanged) {
	auto bad = [](int a) {
		int L = lev[a], k = pos[a];
		if(k > 0) {
			int b = lv[L][k - 1];
			if(par[b] == par[a] && max_depth[b] < max_depth[a]) return true;
		}
		if(k + 1 < lv_sz[L]) {
			int b = lv[L][k + 1];
			if(par[b] == par[a] && max_depth[a] < max_depth[b]) return true;
		}
		return false;
	};

	nchanged = 0;
	max_depth[v] = lev[v];
	for(int a = v; par[a] != -1; ) {
		int q = par[a];
		if(adj[q][par[q] != -1] != a || max_depth[q] == max_depth[a]) break;
		changed[nchanged] = q, old[nchanged++] = max_depth[q];
		max_depth[q] = max_depth[a];
		a = q;
	}

	if(bad(v)) return true;
	for(int i = 0; i < nchanged; ++i)
		if(bad(changed[i])) return true;
	return false;
}

void backtrack(int h, int cur_p, int v) {
	if(v == -1) {
		trees.insert(treePat());
		return;
	}

	int p = lv[h - 1][cur_p];

	par[v] = p;
	adj[p][deg[p]++] = v, adj[v][deg[v]++] = p;
	lev[v] = h, pos[v] = lv_sz[h];
	lv[h][lv_sz[h]++] = v;

	sub[v] = h == 1 ? n - v - 2 : sub[p];

	if(sub_lv_sz[h][sub[v]]++ == 0) ++nsub[h];

	int changed[N], old[N], nchanged;

	if(!prunning(v, changed, old, nchanged)) {
		backtrack(h, cur_p, v - 1);
		if(v && nsub[h] >= 2) backtrack(h + 1, 0, v - 1);
	}

	for(int i = nchanged - 1; i >= 0; --i) max_depth[changed[i]] = old[i];

	if(--sub_lv_sz[h][sub[v]] == 0) --nsub[h];

	--deg[p], --deg[v], --lv_sz[h];

	if(cur_p + 1 < lv_sz[h - 1]) {
		int a = lv[h-1][cur_p], b = lv[h-1][cur_p+1], k = cur_p;
		while(k < lv_sz[h-1] && par[a] == par[lv[h-1][k]]) ++k;
		if(par[a]!=par[b] || deg[a] > 1) backtrack(h, cur_p + 1, v);
		else if(k < lv_sz[h-1]) backtrack(h, k, v);
	}
}

int main(int argc, char* argv[]) {

	int save;

	if(argc < 3 || sscanf(argv[1], "%d", &n) <= 0 || sscanf(argv[2], "%d", &save) <= 0) {
		cout << "use: ./trees <nós> <save=0/1>\n";
		return 0;
	} else if(n > 24 || n < 4) {
		cout << "o número de nós deve ser entre 4 e 24\n";
		return 0;
	} else if(save && argc < 4) {
		cout << "use: ./trees <nós> 1 <arquivo>\n";
		return 0;
	}

	trees.resize(2 * expected_trees[n]);

	lv[0][0] = n - 1, lv_sz[0] = 1;
	par[n - 1] = -1;
	lev[n - 1] = pos[n - 1] = max_depth[n - 1] = 0;

	backtrack(1, 0, n - 2);

	if(save) {
		ofstream fs(argv[3], ofstream :: binary);
		int cnt_trees = trees.size();
		fs.write((const char*)&n, sizeof(int));
		fs.write((const char*)&cnt_trees, sizeof(int));
		const int B = 1 << 16;
		static uint64_t buf[B];
		int len = 0;
		for(uint64_t t : trees) {
			buf[len++] = t;
			if(len == B) fs.write((const char*)buf, sizeof(uint64_t) * len), len = 0;
		}
		fs.write((const char*)buf, sizeof(uint64_t) * len);
		fs.close();
	}

	cout << "foram encontradas " << trees.size() << " árvores não rotuladas\n";

	return 0;
}
