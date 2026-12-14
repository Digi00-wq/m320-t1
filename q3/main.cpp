#include <absl/container/flat_hash_map.h>
#include <absl/container/flat_hash_set.h>
#include <absl/container/node_hash_map.h>
#include <absl/container/node_hash_set.h>
#include <absl/status/status.h>
#include <absl/status/statusor.h>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <print>
#include <span>
#include <spanstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

struct Token {
    enum { WORD, OPERAND } type;
    std::string s;
};

class DocSearcher {
    absl::node_hash_map<uint64_t, std::string> docs;
    absl::flat_hash_map<std::string, absl::node_hash_map<uint64_t, uint64_t>> refs;
    uint64_t next_id = 0;

    std::vector<Token> tokenize(std::spanstream&& stream) {
        std::vector<Token> tokens;

        std::string word;
        int c = stream.get();
        while (c != EOF) {
            if (std::isspace(static_cast<unsigned char>(c))) {
                if (!word.empty()) {
                    tokens.push_back({Token::WORD, word});
                    word.clear();
                }
            } else if (c == '&' || c == '|' || c == '(' || c == ')' || c == '!') {
                if (!word.empty()) {
                    tokens.push_back({Token::WORD, word});
                    word.clear();
                }
                tokens.push_back({Token::OPERAND, std::string(1, static_cast<char>(c))});
            } else {
                word += static_cast<char>(c);
            }

            c = stream.get();
        }

        if (!word.empty())
            tokens.push_back({Token::WORD, word});

        return tokens;
    }

    absl::node_hash_set<uint64_t> setAnd(const absl::node_hash_set<uint64_t>& a,
                                         const absl::node_hash_set<uint64_t>& b) const {
        absl::node_hash_set<uint64_t> res;
        for (uint64_t id : a) {
            if (b.contains(id))
                res.insert(id);
        }
        return res;
    }

    absl::node_hash_set<uint64_t> setOr(const absl::node_hash_set<uint64_t>& a,
                                        const absl::node_hash_set<uint64_t>& b) const {
        absl::node_hash_set<uint64_t> res = a;
        for (uint64_t id : b)
            res.insert(id);
        return res;
    }

    absl::node_hash_set<uint64_t> setNot(const absl::node_hash_set<uint64_t>& a) const {
        absl::node_hash_set<uint64_t> res;
        for (const auto& [id, _] : docs) {
            if (!a.contains(id))
                res.insert(id);
        }
        return res;
    }

    absl::StatusOr<absl::node_hash_set<uint64_t>> parseAtom(std::span<Token> tokens, size_t& i) {
        if (i >= tokens.size())
            return absl::InvalidArgumentError("Unexpected end of query");

        if (tokens[i].type == Token::OPERAND && tokens[i].s == "!") {
            i++;
            auto inner = parseAtom(tokens, i);
            if (!inner.ok())
                return inner;
            return setNot(*inner);
        }

        if (tokens[i].type == Token::OPERAND && tokens[i].s == "(") {
            i++;
            auto inner = parseExpr(tokens, i);
            if (!inner.ok())
                return inner;
            if (i >= tokens.size() || tokens[i].type != Token::OPERAND || tokens[i].s != ")")
                return absl::InvalidArgumentError("Missing closing parenthesis");
            i++;
            return inner;
        }

        if (tokens[i].type == Token::WORD) {
            const std::string& word = tokens[i++].s;
            absl::node_hash_set<uint64_t> set;
            if (auto it = refs.find(word); it != refs.end()) {
                for (const auto& [id, _] : it->second)
                    set.insert(id);
            }
            return set;
        }

        return absl::InvalidArgumentError("Unexpected token: " + tokens[i].s);
    }

    absl::StatusOr<absl::node_hash_set<uint64_t>> parseExpr(std::span<Token> tokens, size_t& i) {
        auto res = parseAtom(tokens, i);
        if (!res.ok())
            return res;

        while (i < tokens.size()) {
            if (tokens[i].type == Token::OPERAND && tokens[i].s == ")")
                break;

            if (tokens[i].type != Token::OPERAND || (tokens[i].s != "&" && tokens[i].s != "|"))
                return absl::InvalidArgumentError("Expected '&' or '|'");

            char op = tokens[i++].s[0];

            auto rhs = parseAtom(tokens, i);
            if (!rhs.ok())
                return rhs;

            if (op == '&')
                res = setAnd(*res, *rhs);
            else
                res = setOr(*res, *rhs);
        }

        return res;
    }

  public:
    absl::Status addDocument(std::string path) {
        std::ifstream f(path);

        if (!f)
            return absl::InvalidArgumentError("Path does not exist");

        uint64_t id = next_id++;
        docs[id] = path;

        std::string token;

        int c = f.get();
        while (c != EOF) {
            if (isalnum(c)) {
                token += std::string(1, static_cast<char>(tolower(c)));
            } else {
                if (token.length()) {
                    refs[token][id]++;
                    token.clear();
                }
            }

            c = f.get();
        }

        if (token.length()) {
            refs[token][id]++;
            token.clear();
        }

        return absl::OkStatus();
    }

    absl::StatusOr<std::vector<std::pair<uint64_t, uint64_t>>> query(std::spanstream&& query) {
        std::vector<Token> tokens = tokenize(std::move(query));
        if (tokens.empty())
            return absl::InvalidArgumentError("Empty query");

        size_t i = 0;
        auto res = parseExpr(tokens, i);
        if (!res.ok())
            return res.status();

        if (i != tokens.size())
            return absl::InvalidArgumentError("Unexpected token: " + tokens[i].s);

        std::vector<const absl::node_hash_map<uint64_t, uint64_t>*> word_maps;
        absl::flat_hash_set<std::string_view> seen;
        for (const Token& t : tokens) {
            if (t.type == Token::WORD && seen.insert(t.s).second) {
                if (auto it = refs.find(t.s); it != refs.end())
                    word_maps.push_back(&it->second);
            }
        }

        std::vector<std::pair<uint64_t, uint64_t>> out;
        out.reserve(res->size());
        for (uint64_t id : *res) {
            uint64_t total = 0;
            for (const auto* m : word_maps) {
                if (auto it = m->find(id); it != m->end())
                    total += it->second;
            }
            out.push_back({id, total});
        }

        std::sort(out.begin(), out.end(), [](const auto& a, const auto& b) {
            if (a.second != b.second)
                return a.second > b.second;
            return a.first < b.first;
        });

        return out;
    }

    const std::string* getDocumentString(uint64_t id) const {
        auto it = docs.find(id);
        if (it == docs.end())
            return nullptr;
        return &it->second;
    }
};

int main() {
    std::println("Welcome to docsearch :)");
    std::println("Commands:");
    std::println(" * `add <path>` : Add a document");
    std::println(" * `search <query>` : Search a query");
    std::println("Queries can contain parentheses, &, |, ! and words");

    DocSearcher searcher;

    while (true) {
        std::string line;
        std::print("> ");
        std::fflush(stdout);

        if (!std::getline(std::cin, line))
            break;

        std::spanstream line_stream(line);

        std::string cmd;
        if (!(line_stream >> cmd)) {
            std::println("Invalid command");
            continue;
        }

        if (cmd == "add") {
            std::string path;
            if (!(line_stream >> path)) {
                std::println("Document path missing");
                continue;
            }
            absl::Status status = searcher.addDocument(path);
            if (!status.ok()) {
                std::println("{}", status.message());
                continue;
            }
        } else if (cmd == "search") {
            auto res = searcher.query(std::move(line_stream));
            if (!res.ok()) {
                std::println("{}", res.status().message());
                continue;
            }
            for (const auto& [id, count] : *res) {
                if (const std::string* doc = searcher.getDocumentString(id))
                    std::println(" * {} ({})", *doc, count);
            }
        } else {
            std::println("Invalid command");
            continue;
        }
    }
}
