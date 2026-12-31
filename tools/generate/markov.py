import json
from argparse import ArgumentParser
from collections import defaultdict
from itertools import chain
from pathlib import Path

type KGram = tuple[str, ...]

WORD_BEGIN = "^"
WORD_END = "$"


def main():
    parser = ArgumentParser()
    _ = parser.add_argument("--corpus", type=Path, default=Path("data/corpus.txt"))
    _ = parser.add_argument("--max-length", "-l", type=int, default=40)
    _ = parser.add_argument("--order", type=int, default=1)
    _ = parser.add_argument(
        "--output", "-o", type=Path, default=Path("src/generated/markov.cpp")
    )

    args = parser.parse_args()
    output = Path(args.output)
    corpus = Path(args.corpus)
    order = int(args.order)

    state_begin = [WORD_BEGIN] * order

    trans: defaultdict[tuple[str, ...], list[tuple[str, ...]]] = defaultdict(list)

    with open(corpus, encoding="utf-8") as file:
        for line in file:
            line = line.strip().lower()
            if not line:
                continue

            words = state_begin + line.split() + [WORD_END]
            for i in range(len(words) - order):
                a = tuple(words[i : i + order])
                b = tuple(words[i + 1 : i + 1 + order])
                trans[a].append(b)

    states = list(set(trans.keys()) | set(chain.from_iterable(trans.values())))
    vocabulary = list(set(chain.from_iterable(states)))

    state_id = {s: i for i, s in enumerate(states)}
    word_id = {w: i for i, w in enumerate(vocabulary)}

    def state_name(id: int) -> str:
        return f"STATE_{id}"

    def chain_name(id: int) -> str:
        return f"CHAIN_{id}"

    with open(output, "w") as out_file:
        out_file.writelines(
            [
                "#include <Arduino.h>\n",
                "#include <string_view>\n",
                "#include <array>\n",
                '#include "generated/markov.hpp"\n',
                "\n",
                "namespace {\n",
                "constexpr auto VOCABULARY_ARR = std::to_array<const std::string_view>({\n",
            ]
        )
        out_file.writelines(f"    {json.dumps(w)},\n" for w in vocabulary)
        out_file.writelines(
            [
                "});\n",
                "\n",
            ]
        )
        out_file.writelines(
            f'constexpr std::array<const std::size_t, {len(s)}> {state_name(sid)} = {{{", ".join(str(word_id[w]) for w in s)}}};\n'
            for sid, s in enumerate(states)
        )
        out_file.writelines(
            [
                "\n",
            ]
        )
        out_file.writelines(
            f'constexpr std::array<const std::size_t, {len(trans[s])}> {chain_name(sid)} = {{{", ".join(str(state_id[dst]) for dst in trans[s])}}};\n'
            for sid, s in enumerate(states)
        )
        out_file.writelines(
            [
                "\n",
                "constexpr auto CHAIN_ARR = std::to_array<const std::span<const std::size_t>>({\n",
            ]
        )
        out_file.writelines(f"    {chain_name(sid)},\n" for sid in range(len(states)))
        out_file.writelines(
            [
                "});\n",
                "\n",
                "constexpr auto STATES_ARR = std::to_array<const std::span<const std::size_t>>({\n",
            ]
        )
        out_file.writelines(f"    {state_name(sid)},\n" for sid in range(len(states)))
        out_file.writelines(
            [
                "});\n",
                "}\n",
                "\n",
                "namespace markov {\n",
                f"const std::size_t SID_BEGIN = {state_id[tuple(state_begin)]};\n",
                f"const std::size_t WID_END = {word_id[WORD_END]};\n",
                "const std::span<const std::string_view> VOCABULARY{VOCABULARY_ARR};\n",
                "const std::span<const std::span<const std::size_t>> STATES{STATES_ARR};\n",
                "const std::span<const std::span<const std::size_t>> CHAIN{CHAIN_ARR};\n",
                "}\n",
            ]
        )


if __name__ == "__main__":
    main()
