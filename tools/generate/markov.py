from argparse import ArgumentParser
from collections import defaultdict
from itertools import pairwise
from pathlib import Path


def main():
    parser = ArgumentParser()
    _ = parser.add_argument("--corpus", type=Path, default=Path("data/corpus.txt"))
    _ = parser.add_argument("--max-length", "-l", type=int, default=40)
    _ = parser.add_argument(
        "--output", "-o", type=Path, default=Path("src/generated/markov.cpp")
    )

    args = parser.parse_args()

    chain: defaultdict[str, list[str]] = defaultdict(list)
    chain["$"] = []

    with open(args.corpus, encoding="utf-8") as file:
        for line in file:
            line = line.strip()
            if not line:
                continue

            words = ["^"] + line.split() + ["$"]
            for a, b in pairwise(words):
                chain[a].append(b)

    vocabulary = list(chain.keys())
    vocabulary_map = {s: i for i, s in enumerate(vocabulary)}

    def chain_name(id: int) -> str:
        return f"CHAIN_{id}"

    with open(args.output, "w") as out_file:
        out_file.writelines(
            [
                "#include <Arduino.h>\n",
                "#include <string_view>\n",
                "#include <array>\n",
                '#include "generated/markov.hpp"\n',
                "\n",
                "namespace {\n",
                "const auto VOCABULARY_ARR = std::to_array<const std::string_view>({\n",
            ]
        )
        out_file.writelines(f'    "{word}",\n' for word in vocabulary)
        out_file.writelines(
            [
                "});\n",
                "\n",
            ]
        )
        out_file.writelines(
            f'constexpr std::array<const std::size_t, {len(chain[word])}> {chain_name(id)} = {{{", ".join(str(vocabulary_map[w]) for w in chain[word])}}};\n'
            for id, word in enumerate(vocabulary)
        )
        out_file.writelines(
            [
                "\n",
                "constexpr auto CHAIN_ARR = std::to_array<const std::span<const std::size_t>>({\n",
            ]
        )
        out_file.writelines(f"    {chain_name(id)},\n" for id in range(len(vocabulary)))
        out_file.writelines(
            [
                "});\n",
                "}\n",
                "\n",
                "namespace markov {\n",
                f"const std::size_t WID_BEGIN = {vocabulary_map['^']};\n",
                f"const std::size_t WID_END = {vocabulary_map['$']};\n",
                "const std::span<const std::string_view> VOCABULARY{VOCABULARY_ARR};\n",
                "const std::span<const std::span<const std::size_t>> CHAIN{CHAIN_ARR};\n",
                "}\n",
            ]
        )


if __name__ == "__main__":
    main()
