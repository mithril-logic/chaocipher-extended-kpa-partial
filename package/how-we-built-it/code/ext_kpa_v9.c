/*
 * Extended Chaocipher Known-Plaintext Attack (KPA) v7
 * Major breakthroughs:
 *  1. AVX2 SIMD state engine: 72-byte State (32-byte L, 32-byte R, metadata; NO posL/posR,
 *     NO rebuild_pos!). Char lookup via _mm256_cmpeq_epi8 + movemask + ctz (2 insns),
 *     empty-slot bitmask via movemask(vL & vR) (1 insn), precomputed 26x26 permutation tables.
 *  2. Fixes tie-bucket slaughter bug: uniform Bresenham strided sampling across hist[cut_b]
 *     instead of taking the first tie_budget states (which previously killed s0=1 subtrees).
 *  3. Anchor neighborhood deduplication (|t0 - t0'| >= 4 same dir first) so distinct windows
 *     are searched before shifted copies.
 *  4. Progressive beam up to max_beam with dual scoring (balanced linear + Bayesian posterior)
 *     and immediate mid-stream verification at kL>=25 && kR>=25.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <immintrin.h>

typedef struct __attribute__((aligned(32))) {
    int8_t L[32];      // bytes 0..25 valid (-1 = empty, 0..25 = letter), 26..31 = 0
    int8_t R[32];      // bytes 0..25 valid (-1 = empty, 0..25 = letter), 26..31 = 0
    int8_t kL;
    int8_t kR;
    int16_t matches;
    float score;
} State;

static uint8_t PERM_L_TBL[26][26];
static uint8_t PERM_R_TBL[26][26];
static uint8_t UNPERM_L_TBL[26][26];
static uint8_t UNPERM_R_TBL[26][26];

static void init_perm_tables(void) {
    for (int pos = 0; pos < 26; pos++) {
        uint8_t tmp[26];
        // perm_L
        for (int i = 0; i < 26; i++) tmp[i] = (uint8_t)((i + pos) % 26);
        PERM_L_TBL[pos][0] = tmp[0];
        for (int i = 1; i <= 12; i++) PERM_L_TBL[pos][i] = tmp[i + 1];
        PERM_L_TBL[pos][13] = tmp[1];
        for (int i = 14; i < 26; i++) PERM_L_TBL[pos][i] = tmp[i];

        // perm_R
        int shift = (pos + 1) % 26;
        for (int i = 0; i < 26; i++) tmp[i] = (uint8_t)((i + shift) % 26);
        PERM_R_TBL[pos][0] = tmp[0];
        PERM_R_TBL[pos][1] = tmp[1];
        for (int i = 2; i <= 12; i++) PERM_R_TBL[pos][i] = tmp[i + 1];
        PERM_R_TBL[pos][13] = tmp[2];
        for (int i = 14; i < 26; i++) PERM_R_TBL[pos][i] = tmp[i];

        // unperm_L_aligned(rot_left(src, pos))
        for (int i = 0; i < 26; i++) tmp[i] = (uint8_t)((i + pos) % 26);
        UNPERM_L_TBL[pos][0] = tmp[0];
        UNPERM_L_TBL[pos][1] = tmp[13];
        for (int i = 2; i <= 13; i++) UNPERM_L_TBL[pos][i] = tmp[i - 1];
        for (int i = 14; i < 26; i++) UNPERM_L_TBL[pos][i] = tmp[i];

        // unperm_R_aligned(rot_left(src, pos))
        uint8_t rtmp[26];
        rtmp[0] = tmp[0];
        rtmp[1] = tmp[1];
        rtmp[2] = tmp[13];
        for (int i = 3; i <= 13; i++) rtmp[i] = tmp[i - 1];
        for (int i = 14; i < 26; i++) rtmp[i] = tmp[i];
        UNPERM_R_TBL[pos][0] = rtmp[25];
        for (int i = 1; i < 26; i++) UNPERM_R_TBL[pos][i] = rtmp[i - 1];
    }
}

static inline void apply_tbl(const int8_t *src, const uint8_t *tbl, int8_t *dst) {
    for (int i = 0; i < 26; i++) dst[i] = src[tbl[i]];
}

static inline int find_char_avx2(const int8_t *arr, int8_t ch) {
    __m256i v = _mm256_load_si256((const __m256i *)arr);
    __m256i c = _mm256_set1_epi8(ch);
    uint32_t m = (uint32_t)_mm256_movemask_epi8(_mm256_cmpeq_epi8(v, c)) & 0x03FFFFFFu;
    return m ? __builtin_ctz(m) : -1;
}

static inline uint32_t empty_mask_fwd(const State *st) {
    __m256i vL = _mm256_load_si256((const __m256i *)st->L);
    __m256i vR = _mm256_load_si256((const __m256i *)st->R);
    return (uint32_t)_mm256_movemask_epi8(_mm256_and_si256(vL, vR)) & 0x03FFFFFFu;
}

static inline uint32_t empty_mask_bwd(const State *st) {
    __m256i vL = _mm256_load_si256((const __m256i *)st->L);
    __m256i vR = _mm256_load_si256((const __m256i *)st->R);
    uint32_t mL = (uint32_t)_mm256_movemask_epi8(vL) & 0x03FFFFFFu;
    uint32_t mR = (uint32_t)_mm256_movemask_epi8(vR) & 0x03FFFFFFu;
    uint32_t mR_rot = ((mR << 1) | (mR >> 25)) & 0x03FFFFFFu;
    return mL & mR_rot;
}

static inline int find_char_scalar(const int8_t *arr, int8_t ch) {
    for (int i = 0; i < 26; i++) if (arr[i] == ch) return i;
    return -1;
}

static int verify_and_encipher(const int8_t *pt, const int8_t *ct, int n,
                               const int8_t *L0, const int8_t *R0, const int8_t *K) {
    int8_t L[26], R[26], L2[26], R2[26];
    memcpy(L, L0, 26); memcpy(R, R0, 26);
    for (int t = 0; t < n; t++) {
        int pos;
        if (K[t] == 0) {
            pos = find_char_scalar(R, pt[t]);
            if (pos < 0 || L[pos] != ct[t]) return 0;
        } else {
            pos = find_char_scalar(L, pt[t]);
            if (pos < 0 || R[pos] != ct[t]) return 0;
        }
        apply_tbl(L, PERM_L_TBL[pos], L2);
        apply_tbl(R, PERM_R_TBL[pos], R2);
        memcpy(L, L2, 26); memcpy(R, R2, 26);
    }
    return 1;
}

static int fill_single_missing(int8_t *arr) {
    int miss = 0, midx = -1, seen[26] = {0};
    for (int i = 0; i < 26; i++) {
        if (arr[i] < 0) { miss++; midx = i; } else seen[arr[i]] = 1;
    }
    if (miss == 0) return 1;
    if (miss == 1) {
        for (int c = 0; c < 26; c++) if (!seen[c]) arr[midx] = (int8_t)c;
        return 1;
    }
    return 0;
}

static int forward_dfs(int t, const int8_t *L, const int8_t *R,
                       const int8_t *pt, const int8_t *ct, int n,
                       int8_t *out_K, int *nodes) {
    if (++(*nodes) > 50000) return 0;
    if (t == n) return 1;
    int8_t p = pt[t], c = ct[t];
    int max_side = (p == c) ? 1 : 2;
    for (int side = 0; side < max_side; side++) {
        int8_t lc = (side == 0) ? c : p;
        int8_t rc = (side == 0) ? p : c;
        int i = find_char_scalar(L, lc);
        if (R[i] == rc) {
            out_K[t] = (int8_t)side;
            int8_t L2[26], R2[26];
            apply_tbl(L, PERM_L_TBL[i], L2);
            apply_tbl(R, PERM_R_TBL[i], R2);
            if (forward_dfs(t + 1, L2, R2, pt, ct, n, out_K, nodes)) return 1;
        }
    }
    return 0;
}

static int unwind_dfs(int t, const int8_t *L, const int8_t *R,
                      const int8_t *pt, const int8_t *ct, int n,
                      int8_t *out_L0, int8_t *out_R0, int8_t *out_K, int *nodes) {
    if (++(*nodes) > 50000) return 0;
    if (t < 0) {
        int fnodes = 0;
        if (!forward_dfs(0, L, R, pt, ct, n, out_K, &fnodes)) return 0;
        if (!verify_and_encipher(pt, ct, n, L, R, out_K)) return 0;
        memcpy(out_L0, L, 26); memcpy(out_R0, R, 26);
        return 1;
    }
    int8_t p = pt[t], c = ct[t];
    int max_side = (p == c) ? 1 : 2;
    for (int side = 0; side < max_side; side++) {
        int8_t lc = (side == 0) ? c : p;
        int8_t rc = (side == 0) ? p : c;
        int i = find_char_scalar(L, lc);
        int ridx = (i == 0) ? 25 : (i - 1);
        if (R[ridx] == rc) {
            out_K[t] = (int8_t)side;
            int8_t Lnext[26], Rnext[26];
            apply_tbl(L, UNPERM_L_TBL[i], Lnext);
            apply_tbl(R, UNPERM_R_TBL[i], Rnext);
            if (unwind_dfs(t - 1, Lnext, Rnext, pt, ct, n, out_L0, out_R0, out_K, nodes)) return 1;
        }
    }
    return 0;
}

static int verify_from_boundary(int t_after, const int8_t *L_in, const int8_t *R_in,
                                const int8_t *pt, const int8_t *ct, int n,
                                int8_t *out_L0, int8_t *out_R0, int8_t *out_K) {
    int8_t L[26], R[26];
    memcpy(L, L_in, 26); memcpy(R, R_in, 26);
    if (!fill_single_missing(L) || !fill_single_missing(R)) return 0;
    int nodes = 0;
    return unwind_dfs(t_after - 1, L, R, pt, ct, n, out_L0, out_R0, out_K, &nodes);
}

#define NBUCKETS 4096
static float LOG2_FACT[27];
static float LOG2_TBL[27];

static inline float eval_score(int mode, int kL, int kR, int matches) {
    if (mode == 0) {
        int diff = kL - kR; if (diff < 0) diff = -diff;
        return -(float)(kL + kR) + 0.05f * (float)matches - 0.03f * (float)diff;
    } else {
        return (LOG2_FACT[26 - kL] + LOG2_FACT[26 - kR]) - 2.0f * LOG2_FACT[26] + 0.005f * (float)matches;
    }
}

static inline int score_bucket(int mode, float sc) {
    int b = (mode == 0) ? (int)((sc + 60.0f) * 50.0f) : (int)((sc + 180.0f) * 20.0f);
    if (b < 0) b = 0;
    if (b >= NBUCKETS) b = NBUCKETS - 1;
    return b;
}

static int run_anchor_dir(const int8_t *pt, const int8_t *ct, int n,
                          int t0, int dir, int mode, int beam,
                          State *bufA, State *bufB,
                          int8_t *out_L0, int8_t *out_R0, int8_t *out_K) {
    State *cur = bufA, *nxt = bufB;
    int cur_n = 0;

    int8_t p0 = pt[t0], c0 = ct[t0];
    int max_s0 = (p0 == c0) ? 1 : 2;
    for (int s0 = 0; s0 < max_s0; s0++) {
        State *st = &cur[cur_n++];
        memset(st->L, -1, 26); memset(st->L + 26, 0, 6);
        memset(st->R, -1, 26); memset(st->R + 26, 0, 6);
        int8_t lc0 = (s0 == 0) ? c0 : p0;
        int8_t rc0 = (s0 == 0) ? p0 : c0;
        if (dir == 1) {
            int8_t Ltmp[26], Rtmp[26];
            memset(Ltmp, -1, 26); memset(Rtmp, -1, 26);
            Ltmp[0] = lc0; Rtmp[0] = rc0;
            apply_tbl(Ltmp, PERM_L_TBL[0], st->L);
            apply_tbl(Rtmp, PERM_R_TBL[0], st->R);
        } else {
            int8_t Ltmp[26], Rtmp[26];
            memset(Ltmp, -1, 26); memset(Rtmp, -1, 26);
            Ltmp[0] = lc0; Rtmp[25] = rc0;
            apply_tbl(Ltmp, UNPERM_L_TBL[0], st->L);
            apply_tbl(Rtmp, UNPERM_R_TBL[0], st->R);
        }
        st->kL = 1; st->kR = 1; st->matches = 0;
        st->score = eval_score(mode, 1, 1, 0);
    }

    int t = t0 + dir;
    int dt = 0;
    int active_beam = beam;
    static int hist[NBUCKETS];

    while (t >= 0 && t < n) {
        dt++;
        if (cur_n == 0) return 0;

        int best_m = 0, best_kL = 0, best_kR = 0;
        int has_full = 0;
        for (int bi = 0; bi < cur_n; bi++) {
            if (cur[bi].matches > best_m) best_m = cur[bi].matches;
            if (cur[bi].kL > best_kL) best_kL = cur[bi].kL;
            if (cur[bi].kR > best_kR) best_kR = cur[bi].kR;
            if (cur[bi].kL >= 25 && cur[bi].kR >= 25) has_full = 1;
        }
        if (has_full) {
            int t_after = (dir == 1) ? t : (t + 1);
            int checked = 0;
            for (int bi = 0; bi < cur_n && checked < 64; bi++) {
                if (cur[bi].kL >= 25 && cur[bi].kR >= 25) {
                    checked++;
                    if (verify_from_boundary(t_after, cur[bi].L, cur[bi].R, pt, ct, n, out_L0, out_R0, out_K))
                        return 1;
                }
            }
        }

        if (dt >= 28 && best_m >= 10 && best_kL >= 17 && best_kR >= 17) {
            active_beam = 256;
        }
        if (dt == 26 && best_m < 3) return 0;
        if (dt == 40 && best_m < 8) return 0;
        if (dt == 55 && best_m < 14) return 0;

        int8_t p = pt[t], c = ct[t];
        int max_side = (p == c) ? 1 : 2;

        memset(hist, 0, sizeof(hist));
        int total_children = 0;
        for (int bi = 0; bi < cur_n; bi++) {
            const State *st = &cur[bi];
            for (int side = 0; side < max_side; side++) {
                int8_t lc = (side == 0) ? c : p;
                int8_t rc = (side == 0) ? p : c;
                int i = find_char_avx2(st->L, lc);
                int j = find_char_avx2(st->R, rc);
                if (dir == 1) {
                    if (i >= 0 && j >= 0) {
                        if (i != j) continue;
                        hist[score_bucket(mode, eval_score(mode, st->kL, st->kR, st->matches + 1))]++;
                        total_children++;
                    } else if (i >= 0) {
                        if (st->R[i] >= 0) continue;
                        hist[score_bucket(mode, eval_score(mode, st->kL, st->kR + 1, st->matches))]++;
                        total_children++;
                    } else if (j >= 0) {
                        if (st->L[j] >= 0) continue;
                        hist[score_bucket(mode, eval_score(mode, st->kL + 1, st->kR, st->matches))]++;
                        total_children++;
                    } else {
                        int ne = __builtin_popcount(empty_mask_fwd(st));
                        if (ne == 0) continue;
                        hist[score_bucket(mode, eval_score(mode, st->kL + 1, st->kR + 1, st->matches))] += ne;
                        total_children += ne;
                    }
                } else {
                    if (i >= 0 && j >= 0) {
                        int ridx = (i == 0) ? 25 : (i - 1);
                        if (ridx != j) continue;
                        hist[score_bucket(mode, eval_score(mode, st->kL, st->kR, st->matches + 1))]++;
                        total_children++;
                    } else if (i >= 0) {
                        int ridx = (i == 0) ? 25 : (i - 1);
                        if (st->R[ridx] >= 0) continue;
                        hist[score_bucket(mode, eval_score(mode, st->kL, st->kR + 1, st->matches))]++;
                        total_children++;
                    } else if (j >= 0) {
                        int lidx = (j == 25) ? 0 : (j + 1);
                        if (st->L[lidx] >= 0) continue;
                        hist[score_bucket(mode, eval_score(mode, st->kL + 1, st->kR, st->matches))]++;
                        total_children++;
                    } else {
                        int ne = __builtin_popcount(empty_mask_bwd(st));
                        if (ne == 0) continue;
                        hist[score_bucket(mode, eval_score(mode, st->kL + 1, st->kR + 1, st->matches))] += ne;
                        total_children += ne;
                    }
                }
            }
        }
        if (total_children == 0) return 0;

        int cut_b = 0, strict_above = 0;
        int tie_total = 1, tie_budget = active_beam;
        if (total_children > active_beam) {
            int acc = 0;
            for (int b = NBUCKETS - 1; b >= 0; b--) {
                if (acc + hist[b] >= active_beam) {
                    cut_b = b;
                    strict_above = acc;
                    tie_total = hist[b];
                    tie_budget = active_beam - strict_above;
                    break;
                }
                acc += hist[b];
            }
        } else {
            cut_b = -1; // keep everything
        }

        // Uniform Bresenham strided sampling across the tie bucket!
        int64_t tie_acc = tie_total / 2;
        int nxt_n = 0;

        #define ACCEPT_TIE(b_) ((b_) > cut_b || ((b_) == cut_b && ((tie_acc += tie_budget) >= tie_total ? (tie_acc -= tie_total, 1) : 0)))

        for (int bi = 0; bi < cur_n; bi++) {
            const State *st = &cur[bi];
            for (int side = 0; side < max_side; side++) {
                int8_t lc = (side == 0) ? c : p;
                int8_t rc = (side == 0) ? p : c;
                int i = find_char_avx2(st->L, lc);
                int j = find_char_avx2(st->R, rc);
                if (dir == 1) {
                    if (i >= 0 && j >= 0) {
                        if (i != j) continue;
                        float nsc = eval_score(mode, st->kL, st->kR, st->matches + 1);
                        int b = score_bucket(mode, nsc);
                        if (!ACCEPT_TIE(b)) continue;
                        State *ns = &nxt[nxt_n++];
                        apply_tbl(st->L, PERM_L_TBL[i], ns->L);
                        apply_tbl(st->R, PERM_R_TBL[i], ns->R);
                        ns->kL = st->kL; ns->kR = st->kR;
                        ns->matches = st->matches + 1; ns->score = nsc;
                    } else if (i >= 0) {
                        if (st->R[i] >= 0) continue;
                        float nsc = eval_score(mode, st->kL, st->kR + 1, st->matches);
                        int b = score_bucket(mode, nsc);
                        if (!ACCEPT_TIE(b)) continue;
                        State *ns = &nxt[nxt_n++];
                        int8_t Rtmp[26]; memcpy(Rtmp, st->R, 26); Rtmp[i] = rc;
                        apply_tbl(st->L, PERM_L_TBL[i], ns->L);
                        apply_tbl(Rtmp, PERM_R_TBL[i], ns->R);
                        ns->kL = st->kL; ns->kR = st->kR + 1;
                        ns->matches = st->matches; ns->score = nsc;
                    } else if (j >= 0) {
                        if (st->L[j] >= 0) continue;
                        float nsc = eval_score(mode, st->kL + 1, st->kR, st->matches);
                        int b = score_bucket(mode, nsc);
                        if (!ACCEPT_TIE(b)) continue;
                        State *ns = &nxt[nxt_n++];
                        int8_t Ltmp[26]; memcpy(Ltmp, st->L, 26); Ltmp[j] = lc;
                        apply_tbl(Ltmp, PERM_L_TBL[j], ns->L);
                        apply_tbl(st->R, PERM_R_TBL[j], ns->R);
                        ns->kL = st->kL + 1; ns->kR = st->kR;
                        ns->matches = st->matches; ns->score = nsc;
                    } else {
                        float nsc = eval_score(mode, st->kL + 1, st->kR + 1, st->matches);
                        int b = score_bucket(mode, nsc);
                        if (b < cut_b) continue;
                        uint32_t m = empty_mask_fwd(st);
                        while (m) {
                            int k = __builtin_ctz(m);
                            m &= m - 1;
                            if (!ACCEPT_TIE(b)) continue;
                            State *ns = &nxt[nxt_n++];
                            int8_t Ltmp[26], Rtmp[26];
                            memcpy(Ltmp, st->L, 26); memcpy(Rtmp, st->R, 26);
                            Ltmp[k] = lc; Rtmp[k] = rc;
                            apply_tbl(Ltmp, PERM_L_TBL[k], ns->L);
                            apply_tbl(Rtmp, PERM_R_TBL[k], ns->R);
                            ns->kL = st->kL + 1; ns->kR = st->kR + 1;
                            ns->matches = st->matches; ns->score = nsc;
                        }
                    }
                } else {
                    if (i >= 0 && j >= 0) {
                        int ridx = (i == 0) ? 25 : (i - 1);
                        if (ridx != j) continue;
                        float nsc = eval_score(mode, st->kL, st->kR, st->matches + 1);
                        int b = score_bucket(mode, nsc);
                        if (!ACCEPT_TIE(b)) continue;
                        State *ns = &nxt[nxt_n++];
                        apply_tbl(st->L, UNPERM_L_TBL[i], ns->L);
                        apply_tbl(st->R, UNPERM_R_TBL[i], ns->R);
                        ns->kL = st->kL; ns->kR = st->kR;
                        ns->matches = st->matches + 1; ns->score = nsc;
                    } else if (i >= 0) {
                        int ridx = (i == 0) ? 25 : (i - 1);
                        if (st->R[ridx] >= 0) continue;
                        float nsc = eval_score(mode, st->kL, st->kR + 1, st->matches);
                        int b = score_bucket(mode, nsc);
                        if (!ACCEPT_TIE(b)) continue;
                        State *ns = &nxt[nxt_n++];
                        int8_t Rtmp[26]; memcpy(Rtmp, st->R, 26); Rtmp[ridx] = rc;
                        apply_tbl(st->L, UNPERM_L_TBL[i], ns->L);
                        apply_tbl(Rtmp, UNPERM_R_TBL[i], ns->R);
                        ns->kL = st->kL; ns->kR = st->kR + 1;
                        ns->matches = st->matches; ns->score = nsc;
                    } else if (j >= 0) {
                        int lidx = (j == 25) ? 0 : (j + 1);
                        if (st->L[lidx] >= 0) continue;
                        float nsc = eval_score(mode, st->kL + 1, st->kR, st->matches);
                        int b = score_bucket(mode, nsc);
                        if (!ACCEPT_TIE(b)) continue;
                        State *ns = &nxt[nxt_n++];
                        int8_t Ltmp[26]; memcpy(Ltmp, st->L, 26); Ltmp[lidx] = lc;
                        apply_tbl(Ltmp, UNPERM_L_TBL[lidx], ns->L);
                        apply_tbl(st->R, UNPERM_R_TBL[lidx], ns->R);
                        ns->kL = st->kL + 1; ns->kR = st->kR;
                        ns->matches = st->matches; ns->score = nsc;
                    } else {
                        float nsc = eval_score(mode, st->kL + 1, st->kR + 1, st->matches);
                        int b = score_bucket(mode, nsc);
                        if (b < cut_b) continue;
                        uint32_t m = empty_mask_bwd(st);
                        while (m) {
                            int k = __builtin_ctz(m);
                            m &= m - 1;
                            if (!ACCEPT_TIE(b)) continue;
                            int ridx = (k == 0) ? 25 : (k - 1);
                            State *ns = &nxt[nxt_n++];
                            int8_t Ltmp[26], Rtmp[26];
                            memcpy(Ltmp, st->L, 26); memcpy(Rtmp, st->R, 26);
                            Ltmp[k] = lc; Rtmp[ridx] = rc;
                            apply_tbl(Ltmp, UNPERM_L_TBL[k], ns->L);
                            apply_tbl(Rtmp, UNPERM_R_TBL[k], ns->R);
                            ns->kL = st->kL + 1; ns->kR = st->kR + 1;
                            ns->matches = st->matches; ns->score = nsc;
                        }
                    }
                }
            }
        }
        #undef ACCEPT_TIE

        State *tmp_ptr = cur; cur = nxt; nxt = tmp_ptr;
        cur_n = nxt_n;
        t += dir;
    }

    int t_after = (dir == 1) ? n : 0;
    // First check any nearly-complete states directly
    int rev_n = 0;
    static __attribute__((aligned(32))) State revA[2048], revB[2048];
    for (int trial = 0; trial < 64 && trial < cur_n; trial++) {
        int bi = -1; float bs = -1e9f;
        for (int i = 0; i < cur_n; i++) {
            if (cur[i].score > bs) { bs = cur[i].score; bi = i; }
        }
        if (bi < 0) break;
        if (cur[bi].kL >= 25 && cur[bi].kR >= 25) {
            if (verify_from_boundary(t_after, cur[bi].L, cur[bi].R, pt, ct, n, out_L0, out_R0, out_K))
                return 1;
        } else if (cur[bi].matches >= 8 && cur[bi].kL >= 16 && cur[bi].kR >= 16 && rev_n < 32) {
            revA[rev_n++] = cur[bi];
        }
        cur[bi].score = -1e10f;
    }
    // Reverse-direction continuation from boundary to fill remaining missing letters!
    if (rev_n > 0) {
        int rdir = -dir;
        int rt = (rdir == -1) ? (n - 1) : 0;
        State *rcur = revA, *rnxt = revB;
        int rcur_n = rev_n;
        int rbeam = 1024;
        while (rt >= 0 && rt < n && rcur_n > 0) {
            for (int bi = 0; bi < rcur_n; bi++) {
                if (rcur[bi].kL >= 25 && rcur[bi].kR >= 25) {
                    int r_after = (rdir == 1) ? rt : (rt + 1);
                    if (verify_from_boundary(r_after, rcur[bi].L, rcur[bi].R, pt, ct, n, out_L0, out_R0, out_K))
                        return 1;
                }
            }
            int8_t p = pt[rt], c = ct[rt];
            int max_side = (p == c) ? 1 : 2;
            int rnxt_n = 0;
            for (int bi = 0; bi < rcur_n && rnxt_n < rbeam; bi++) {
                const State *st = &rcur[bi];
                for (int side = 0; side < max_side && rnxt_n < rbeam; side++) {
                    int8_t lc = (side == 0) ? c : p;
                    int8_t rc = (side == 0) ? p : c;
                    int i = find_char_avx2(st->L, lc);
                    int j = find_char_avx2(st->R, rc);
                    if (rdir == 1) {
                        if (i >= 0 && j >= 0) {
                            if (i != j) continue;
                            State *ns = &rnxt[rnxt_n++];
                            apply_tbl(st->L, PERM_L_TBL[i], ns->L);
                            apply_tbl(st->R, PERM_R_TBL[i], ns->R);
                            ns->kL = st->kL; ns->kR = st->kR; ns->matches = st->matches + 1; ns->score = st->score;
                        } else if (i >= 0) {
                            if (st->R[i] >= 0) continue;
                            State *ns = &rnxt[rnxt_n++];
                            int8_t Rtmp[26]; memcpy(Rtmp, st->R, 26); Rtmp[i] = rc;
                            apply_tbl(st->L, PERM_L_TBL[i], ns->L);
                            apply_tbl(Rtmp, PERM_R_TBL[i], ns->R);
                            ns->kL = st->kL; ns->kR = st->kR + 1; ns->matches = st->matches; ns->score = st->score;
                        } else if (j >= 0) {
                            if (st->L[j] >= 0) continue;
                            State *ns = &rnxt[rnxt_n++];
                            int8_t Ltmp[26]; memcpy(Ltmp, st->L, 26); Ltmp[j] = lc;
                            apply_tbl(Ltmp, PERM_L_TBL[j], ns->L);
                            apply_tbl(st->R, PERM_R_TBL[j], ns->R);
                            ns->kL = st->kL + 1; ns->kR = st->kR; ns->matches = st->matches; ns->score = st->score;
                        } else {
                            uint32_t m = empty_mask_fwd(st);
                            while (m && rnxt_n < rbeam) {
                                int k = __builtin_ctz(m); m &= m - 1;
                                State *ns = &rnxt[rnxt_n++];
                                int8_t Ltmp[26], Rtmp[26];
                                memcpy(Ltmp, st->L, 26); memcpy(Rtmp, st->R, 26);
                                Ltmp[k] = lc; Rtmp[k] = rc;
                                apply_tbl(Ltmp, PERM_L_TBL[k], ns->L);
                                apply_tbl(Rtmp, PERM_R_TBL[k], ns->R);
                                ns->kL = st->kL + 1; ns->kR = st->kR + 1; ns->matches = st->matches; ns->score = st->score;
                            }
                        }
                    } else {
                        if (i >= 0 && j >= 0) {
                            int ridx = (i == 0) ? 25 : (i - 1);
                            if (ridx != j) continue;
                            State *ns = &rnxt[rnxt_n++];
                            apply_tbl(st->L, UNPERM_L_TBL[i], ns->L);
                            apply_tbl(st->R, UNPERM_R_TBL[i], ns->R);
                            ns->kL = st->kL; ns->kR = st->kR; ns->matches = st->matches + 1; ns->score = st->score;
                        } else if (i >= 0) {
                            int ridx = (i == 0) ? 25 : (i - 1);
                            if (st->R[ridx] >= 0) continue;
                            State *ns = &rnxt[rnxt_n++];
                            int8_t Rtmp[26]; memcpy(Rtmp, st->R, 26); Rtmp[ridx] = rc;
                            apply_tbl(st->L, UNPERM_L_TBL[i], ns->L);
                            apply_tbl(Rtmp, UNPERM_R_TBL[i], ns->R);
                            ns->kL = st->kL; ns->kR = st->kR + 1; ns->matches = st->matches; ns->score = st->score;
                        } else if (j >= 0) {
                            int lidx = (j == 25) ? 0 : (j + 1);
                            if (st->L[lidx] >= 0) continue;
                            State *ns = &rnxt[rnxt_n++];
                            int8_t Ltmp[26]; memcpy(Ltmp, st->L, 26); Ltmp[lidx] = lc;
                            apply_tbl(Ltmp, UNPERM_L_TBL[lidx], ns->L);
                            apply_tbl(st->R, UNPERM_R_TBL[lidx], ns->R);
                            ns->kL = st->kL + 1; ns->kR = st->kR; ns->matches = st->matches; ns->score = st->score;
                        } else {
                            uint32_t m = empty_mask_bwd(st);
                            while (m && rnxt_n < rbeam) {
                                int k = __builtin_ctz(m); m &= m - 1;
                                int ridx = (k == 0) ? 25 : (k - 1);
                                State *ns = &rnxt[rnxt_n++];
                                int8_t Ltmp[26], Rtmp[26];
                                memcpy(Ltmp, st->L, 26); memcpy(Rtmp, st->R, 26);
                                Ltmp[k] = lc; Rtmp[ridx] = rc;
                                apply_tbl(Ltmp, UNPERM_L_TBL[k], ns->L);
                                apply_tbl(Rtmp, UNPERM_R_TBL[k], ns->R);
                                ns->kL = st->kL + 1; ns->kR = st->kR + 1; ns->matches = st->matches; ns->score = st->score;
                            }
                        }
                    }
                }
            }
            State *tmp = rcur; rcur = rnxt; rnxt = tmp;
            rcur_n = rnxt_n;
            rt += rdir;
        }
    }
    return 0;
}

typedef struct { int t0; int dir; float score; } Anchor;
static int cmp_anchor_desc(const void *a, const void *b) {
    float da = ((const Anchor *)a)->score, db = ((const Anchor *)b)->score;
    return (db > da) - (db < da);
}

static float public_expected_min_score(const int8_t *pt, const int8_t *ct, int n, int t0, int d, int steps) {
    float p_in[26];
    memset(p_in, 0, sizeof(p_in));
    int p0 = pt[t0], c0 = ct[t0];
    if (p0 == c0) p_in[p0] = 1.0f;
    else { p_in[p0] = 0.5f; p_in[c0] = 0.5f; }
    float sc = 0.0f, mn = 0.0f;
    for (int dt = 1; dt <= steps; dt++) {
        int t = t0 + d * dt;
        if (t < 0 || t >= n) break;
        int p = pt[t], c = ct[t];
        float k = 0.0f;
        for (int i = 0; i < 26; i++) k += p_in[i];
        float rem = 26.0f - k; if (rem < 1.0f) rem = 1.0f;
        float ne = rem * rem / 26.0f; if (ne < 1.0f) ne = 1.0f;
        float pp = p_in[p], pc = p_in[c];
        float p_match, p_one, p_gap;
        if (p == c) {
            p_match = pp * pp;
            p_one = 2.0f * pp * (1.0f - pp);
            p_gap = (1.0f - pp) * (1.0f - pp);
            sc += 1.0f;
        } else {
            p_match = pp * pc;
            p_one = pp * (1.0f - pc) + pc * (1.0f - pp);
            p_gap = (1.0f - pp) * (1.0f - pc);
        }
        sc += p_match * LOG2_TBL[26] + p_one * (LOG2_TBL[26] - log2f(rem)) - p_gap * log2f(ne);
        if (sc < mn) mn = sc;
        if (p == c) {
            p_in[p] = 1.0f;
        } else {
            p_in[p] = 1.0f - 0.5f * (1.0f - p_in[p]);
            p_in[c] = 1.0f - 0.5f * (1.0f - p_in[c]);
        }
    }
    return mn;
}

int main(int argc, char **argv) {
    if (argc < 3) {
        fprintf(stderr, "Usage: %s <PT> <CT> [max_beam=600000] [max_anchors=100]\n", argv[0]);
        return 2;
    }
    init_perm_tables();
    const char *pt_s = argv[1];
    const char *ct_s = argv[2];
    int n = (int)strlen(pt_s);
    int max_beam = (argc >= 4) ? atoi(argv[3]) : 600000;
    int max_anchors = (argc >= 5) ? atoi(argv[4]) : 100;

    LOG2_TBL[0] = 0.0f;
    LOG2_FACT[0] = 0.0f;
    for (int i = 1; i <= 26; i++) {
        LOG2_TBL[i] = log2f((float)i);
        LOG2_FACT[i] = LOG2_FACT[i - 1] + LOG2_TBL[i];
    }

    int8_t *pt = malloc(n);
    int8_t *ct = malloc(n);
    for (int i = 0; i < n; i++) { pt[i] = pt_s[i] - 'A'; ct[i] = ct_s[i] - 'A'; }

    Anchor *raw = malloc(2 * n * sizeof(Anchor));
    int nraw = 0;
    for (int dir = -1; dir <= 1; dir += 2) {
        int lo = (dir == 1) ? 0 : 28;
        int hi = (dir == 1) ? (n - 28) : n;
        for (int t0 = lo; t0 < hi; t0++) {
            raw[nraw].t0 = t0;
            raw[nraw].dir = dir;
            raw[nraw].score = public_expected_min_score(pt, ct, n, t0, dir, 28);
            nraw++;
        }
    }
    qsort(raw, nraw, sizeof(Anchor), cmp_anchor_desc);

    // Interleaved anchor selection: top 45 spaced by |d|>=3, then remaining top raw anchors
    Anchor *anchors = malloc(nraw * sizeof(Anchor));
    uint8_t *used = calloc(nraw, 1);
    int na = 0;
    for (int i = 0; i < nraw && na < 45; i++) {
        int ok = 1;
        for (int j = 0; j < na; j++) {
            if (anchors[j].dir == raw[i].dir) {
                int d = anchors[j].t0 - raw[i].t0; if (d < 0) d = -d;
                if (d < 3) { ok = 0; break; }
            }
        }
        if (ok) { anchors[na++] = raw[i]; used[i] = 1; }
    }
    for (int i = 0; i < nraw; i++) {
        if (!used[i]) anchors[na++] = raw[i];
    }
    free(used); free(raw);

    int nsel = na < max_anchors ? na : max_anchors;

    State *bufA = aligned_alloc(32, ((size_t)(max_beam + 64) * sizeof(State) + 31) & ~(size_t)31);
    State *bufB = aligned_alloc(32, ((size_t)(max_beam + 64) * sizeof(State) + 31) & ~(size_t)31);
    int8_t out_L0[26], out_R0[26];
    int8_t *out_K = malloc(n);

        int stages[11][3] = {
        { 20000,   60,  0 },
        { 60000,   80,  0 },
        { 60000,   50,  1 },
        { 200000,  100, 0 },
        { 200000,  60,  1 },
        { 600000,  100, 0 },
        { 600000,  60,  1 },
        { 1500000, 110, 0 },
        { 1500000, 60,  1 },
        { 2500000, 35,  0 },
        { 2500000, 25,  1 },
    };

    int solved = 0, used_t0 = -1, used_dir = 0, used_beam = 0, used_mode = 0, tried = 0;
    for (int stg = 0; stg < 11 && !solved; stg++) {
        int b = stages[stg][0];
        if (b > max_beam) continue;
        int lim = stages[stg][1] < nsel ? stages[stg][1] : nsel;
        int mode = stages[stg][2];
        for (int ai = 0; ai < lim; ai++) {
            tried++;
            if (run_anchor_dir(pt, ct, n, anchors[ai].t0, anchors[ai].dir, mode, b, bufA, bufB, out_L0, out_R0, out_K)) {
                solved = 1; used_t0 = anchors[ai].t0; used_dir = anchors[ai].dir; used_beam = b; used_mode = mode; break;
            }
        }
    }

    if (solved) {
        printf("SOLVED anchor=%d dir=%+d mode=%d beam=%d tried=%d\n", used_t0, used_dir, used_mode, used_beam, tried);
        printf("LEFT=");
        for (int i = 0; i < 26; i++) putchar('A' + out_L0[i]);
        printf("\nRIGHT=");
        for (int i = 0; i < 26; i++) putchar('A' + out_R0[i]);
        printf("\nTAKEOFF=");
        for (int i = 0; i < n; i++) putchar(out_K[i] == 0 ? 'R' : 'L');
        printf("\n");
    } else {
        printf("FAILED tried=%d\n", tried);
    }

    free(bufA); free(bufB); free(anchors); free(pt); free(ct); free(out_K);
    return solved ? 0 : 1;
}
