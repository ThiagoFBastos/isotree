#include <iostream>
#include <fstream>
#include <cstdint>
#include <vector>
#include <stack>
#include <algorithm>
#include <set>
#include <cstring>
#include <cerrno>
#include <cassert>
#include <utility>
#include <queue>
#include <string>
#include <ext/pb_ds/assoc_container.hpp>

using namespace __gnu_pbds;

using adjList = std::vector<std::vector<int>>;

struct splitmix64 {
	size_t operator()(std::uint64_t x) const {
		x += 0x9e3779b97f4a7c15ULL;
		x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ULL;
		x = (x ^ (x >> 27)) * 0x94d049bb133111ebULL;
		return x ^ (x >> 31);
	}
};

struct Pat {
	std::uint64_t val;
	int len;
	bool operator<(const Pat& o) const { return val < o.val; }
};

template <class K, class V>
using ht = gp_hash_table
<K, V, splitmix64, std::equal_to<K>,
direct_mask_range_hashing<>,
linear_probe_fn<>,
hash_standard_resize_policy<
hash_exponential_size_policy<>,
hash_load_check_resize_trigger
<>, true>>;

adjList getAdjList(std::uint64_t, int);
Pat treePat(const adjList&, int, int);
std::uint64_t treePat(const adjList&);
std::pair<int, int> center(const adjList&);

inline adjList getAdjList(std::uint64_t t, int n) {
	adjList adj(n);
	std::stack<int> st;
	
	const int len = 2 * n;
	int v = 0;

	assert(t > 0);
	assert(64 - __builtin_clzll(t) == len);

	for(int i = len - 1; i >= 0; --i) {
		if((t >> i) & 1) {
			assert(!v || !st.empty());
			if(!st.empty()) {
				const int p = st.top();
				adj[p].push_back(v);
				adj[v].push_back(p);
			}
			st.push(v++);
		} else {
			assert(!st.empty());
			st.pop();
		}
	}

	return adj;
}

inline std::pair<int, int> center(const adjList& adj) {
	const int n = static_cast<int>(adj.size());
	int max_time = 0;
	std::queue<int> q;
	std::vector<int> t(n), deg(n);

	for(int i = 0; i < n; ++i) {
		deg[i] = static_cast<int>(adj[i].size());

		if(deg[i] <= 1) {
			t[i] = 0;
			q.push(i);
		}
	}

	while(!q.empty()) {
		const int u = q.front(); 
		
		q.pop();

		max_time = std::max(max_time, t[u]);

		for(const int v : adj[u]) {
			if(--deg[v] != 1) continue;		
			t[v] = 1 + t[u];
			q.push(v);
		}
	}

	std::vector<int> c;

	for(int i = 0; i < n && c.size() < 2; ++i) {
		if(t[i] == max_time)
			c.push_back(i);
	}

	if(c.size() == 2) return {c[0], c[1]};

	return {c[0], -1};	
}

Pat treePat(const adjList& adj, int u, int p) {
	const int deg = static_cast<int>(adj[u].size()) - (p != -1);
	
	std::vector<Pat> sub;

	sub.reserve(deg);

	for(int v : adj[u]) {
		if(v == p) continue;
		sub.push_back(treePat(adj, v, u));
	}

	std::sort(sub.begin(), sub.end());

	Pat pat {.val = 1, .len = 2};

	for(const Pat& c : sub) {
		pat.val = (pat.val << c.len) | c.val;
		pat.len += c.len;
	}

	pat.val <<= 1;

	return pat;
}

inline std::uint64_t treePat(const adjList& adj) {
	const auto [a, b] = center(adj);
	if(b != -1) return std::max(treePat(adj, a, -1), treePat(adj, b, -1)).val;
	return treePat(adj, a, -1).val;
}

constexpr int BUFFER_SIZE = 1 << 16;

std::uint64_t buffer[BUFFER_SIZE];

int main(int argc, char* argv[]) {
	int save;

	if(argc < 3 || sscanf(argv[2], "%d", &save) <= 0) {
		std::cout << "use: ./teste <arquivo> <print=0/1>\n";
		return 1;
	} else if(save && argc < 4) {
		std::cout << "use: ./teste <arquivo> 1 <saida>\n";
		return 1;
	}

	std::ifstream fs(argv[1], std::ifstream::binary);

	if(!fs.is_open()) {
		std::cout << argv[1] << ": " << strerror(errno) << '\n';
		return 1;
	}

	int n, cnt_trees = 0;
	ht<std::uint64_t, null_type> treeCodes;
	std::ofstream print;

	fs.read((char*)&n, sizeof(int));
	fs.read((char*)&cnt_trees, sizeof(int));

	assert(cnt_trees > 0);
	
	treeCodes.resize(cnt_trees);
	
	if(save) {
		print.open(argv[3], std::ofstream::binary);
		if(!print.is_open()) {
			std::cout << argv[3] << ": " << strerror(errno) << '\n';
			return 1;
		}
	}

	for(int i = 0; i < cnt_trees; i += BUFFER_SIZE) {
		const int cnt = std::min(BUFFER_SIZE, cnt_trees - i);

		fs.read((char*)buffer, sizeof(std::uint64_t) * cnt);

		for(int j = 0; j < cnt; ++j) {

			const std::uint64_t code = buffer[j];

			auto adj = getAdjList(code, n);

			const std::uint64_t cannonical = treePat(adj, 0, -1).val;

			assert(code == cannonical);
			assert(treeCodes.insert(cannonical).second);

			if(save) {
				for(int v = 0; v < n; ++v) {
					std::string A(n, '0');
					for(int u : adj[v]) A[u] = '1';
					print << A << '\n';
				}
				print << '\n';
			}
		}
	}
	
	assert(static_cast<int>(treeCodes.size()) == cnt_trees);

	std::cout << "o arquivo foi completamente processado.\n";
	std::cout << "não existem árvores duplicadas nem mal formatadas\n";
	std::cout << "para ver se o número de árvores está correto: https://oeis.org/A000055\n";

	fs.close();

	if(save) print.close();
	
	return 0;
}
