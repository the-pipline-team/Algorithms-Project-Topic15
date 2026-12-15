# Results analysis

The benchmark uses one English computing text (28,525 UTF-8 bytes, 35 patterns) and one Arabic computing text (27,811 bytes, 30 patterns). Each case includes three warm-ups and 21 measured runs. Matchers report overlapping literal matches. Before timing, the benchmark compares each algorithm’s complete position list for each pattern with a brute-force search in the same representation. [Benchmark environment and timing boundaries](../results/README.md)

## One pattern at a time

In byte mode, KMP had the lowest median time per input byte across patterns on the English sample (0.60 ns/byte). BMH had the lowest on the Arabic sample (1.13 ns/byte). Each observation in the comparison is the median build-plus-search time for one pattern divided by the text’s byte length. The reported summary is the median across those patterns. [Single-pattern table](../results/tables/single_ns_per_byte.md)

![Single-pattern comparison](../results/plots/single_language_comparison.png)

Pattern length varies alongside the query’s contents and frequency. For example, BMH’s shift table depends on which symbols occur near the pattern’s end. The scatter plot measures elapsed time for each actual query. Isolating the effect of length or explaining the difference between these two texts would require controlled patterns or counters for shifts, comparisons and partial matches.

![Timing by pattern length](../results/plots/pattern_length.png)

![Variation across queries](../results/plots/single_spread.png)

## Number of patterns

Each point uses the first 1, 2, 4, 8, … patterns in file order, ending with the full list. KMP and BMH perform one search per query. Aho-Corasick shares preprocessing across queries and searches the text once. On the English sample, Aho-Corasick first recorded the lowest median at 32 patterns in both representations. On the Arabic sample, it first led at eight patterns on bytes and 16 on code points. At eight Arabic code-point patterns, KMP’s median was 160.4 µs and Aho-Corasick’s was 161.7 µs. Their measured ranges overlapped (155.0–167.0 µs and 155.1–173.2 µs respectively), so this run does not establish a reliable winner at eight. Changing the order changes which patterns occur in each prefix. The sweep therefore identifies the fastest algorithm at these measured points, without establishing a general crossover count.

![Total time by prefix size](../results/plots/pattern_count.png)

In byte mode, Aho-Corasick took 382.9 µs for the full English list and 335.3 µs for the full Arabic list. Its position lists covered 390 and 264 matches respectively. The bars use the median of the per-run totals. Preprocessing and search each have a separately computed median in the table, so their rounded sum can differ from the plotted total. [Full-list phase timings](../results/tables/multi_pattern.md)

![Full-list total times](../results/plots/multi_pattern.png)

## Bytes, code points and retained memory

The English text has 28,525 code points, the same as its byte length. The Arabic sample has 15,155 code points. With all 30 Arabic patterns, Aho-Corasick took 335.3 µs on bytes and 208.9 µs on decoded code points. KMP and BMH also took less time on the decoded Arabic sample. Both representations were prepared before timing, so these results describe matching when the desired representation is already available. Decoding, normalization and grapheme segmentation are outside the experiment. [Full-list representation comparison](../results/tables/representations.md)

Aho-Corasick retained the most matcher heap storage of the three algorithms for every full list. For the Arabic list it retained 109,808 bytes in byte mode and 56,048 bytes in code-point mode. KMP retained 5,768 and 3,648 bytes respectively. These are live allocator requests for matcher state after preparation. Input and result buffers, allocator overhead and transient allocations are excluded. A complete application’s peak memory also depends on those costs. [Memory measurement method](../results/README.md)

## Limits of interpretation

The results describe one machine, build, corpus and query list per language. Text content, symbol distribution, query order and match frequencies vary together. Repeating these texts increases the input length while preserving their content and introducing concatenation boundaries. Generalization to other documents or claims about the effect of language require additional independently sampled corpora and controlled comparisons. Upstream source revisions and pattern-selection records remain unknown. [Dataset provenance](../datasets/README.md)
