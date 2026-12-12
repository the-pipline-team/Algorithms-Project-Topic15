# References

Starting list. **Check every entry against the publisher page before you cite it**, and put
the BibTeX in the Overleaf project. We need at least 8 surveyed papers for the proposal.

## Classic algorithms
1. D. E. Knuth, J. H. Morris, V. R. Pratt. *Fast pattern matching in strings.* SIAM J. Computing 6(2), 1977.
2. R. S. Boyer, J. S. Moore. *A fast string searching algorithm.* Communications of the ACM 20(10), 1977.
3. R. N. Horspool. *Practical fast searching in strings.* Software: Practice and Experience 10(6), 1980.
4. A. V. Aho, M. J. Corasick. *Efficient string matching: an aid to bibliographic search.* Communications of the ACM 18(6), 1975.
5. D. M. Sunday. *A very fast substring search algorithm.* Communications of the ACM 33(8), 1990.
6. M. Crochemore, D. Perrin. *Two-way string-matching.* Journal of the ACM 38(3), 1991. (the algorithm behind glibc `memmem`)

## Surveys and books
7. S. Faro, T. Lecroq. *The exact online string matching problem: a review of the most recent results.* ACM Computing Surveys 45(2), 2013.
8. G. Navarro, M. Raffinot. *Flexible Pattern Matching in Strings.* Cambridge University Press, 2002.
9. D. Gusfield. *Algorithms on Strings, Trees, and Sequences.* Cambridge University Press, 1997.

## Engineering, SIMD, multi-pattern
10. X. Wang et al. *Hyperscan: a fast multi-pattern regex matcher for modern CPUs.* USENIX NSDI 2019.
11. Vectorscan (portable fork of Intel Hyperscan). https://github.com/VectorCamp/vectorscan

## Encoding and benchmarks
12. F. Yergeau. *UTF-8, a transformation format of ISO 10646.* RFC 3629, 2003.
13. The Unicode Standard, chapter 9.2 (Arabic) and Unicode Standard Annex #15 (normalization forms).
14. P. Ferragina, R. González, G. Navarro, R. Venturini. *Compressed text indexes: from theory to practice.* ACM J. Experimental Algorithmics 13, 2009. (Pizza&Chili corpus)

## To find (Member 5 + whoever has time)
- [ ] ≥ 2 papers on string matching or text processing **specifically for Arabic**
- [ ] ≥ 1 paper on matching directly over UTF-8 / compressed or multi-byte text
- [ ] ≥ 1 paper on cache behaviour of Aho–Corasick automata

## Data sources
- Tanzil Quran text: https://tanzil.net/download/
- Wikipedia dumps: https://dumps.wikimedia.org/
- OpenITI: https://github.com/OpenITI
- Pizza&Chili: http://pizzachili.dcc.uchile.cl/
