#!/usr/bin/env python3
"""Independent reference implementation of Classic and Extended Chaocipher.
Verified against:
  1. Rubin (2010) tutorial example ("WELLDONEISBETTERTHANWELLSAID")
  2. Byrne's Exhibit 1 (first 55 chars, Lasry 2018 Ch. 8.2.2)
  3. Kruh & Deavours Exhibit 5 msg 3 (first 17 chars, Lasry 2018 Ch. 8.2.3)
  4. Calof & Rubin (2015) Advanced example ("SENDMONEY")
  5. Solved Exhibit 6 (messages 1-6, Lasry 2018 Ch. 8.5)
"""

def permute_left(left: list[str], pos: int) -> list[str]:
    # 1. Shift cyclically so pos is at zenith (index 0)
    a = left[pos:] + left[:pos]
    # 2. Extract index 1 (zenith+1), shift 2..13 left to 1..12, insert at 13 (nadir)
    ch = a[1]
    return [a[0]] + a[2:14] + [ch] + a[14:]

def permute_right(right: list[str], pos: int) -> list[str]:
    # 1. Shift cyclically so pos is at zenith (index 0)
    a = right[pos:] + right[:pos]
    # 2. Shift 1 more position left
    a = a[1:] + a[:1]
    # 3. Extract index 2 (zenith+2), shift 3..13 left to 2..12, insert at 13 (nadir)
    ch = a[2]
    return a[:2] + a[3:14] + [ch] + a[14:]

def encipher_extended(pt: str, left_init: str, right_init: str, takeoff: str) -> str:
    left = list(left_init)
    right = list(right_init)
    assert len(left) == 26 and len(set(left)) == 26
    assert len(right) == 26 and len(set(right)) == 26
    assert len(takeoff) >= 1 and set(takeoff) <= {"L", "R"}
    out = []
    tlen = len(takeoff)
    for idx, ch in enumerate(pt):
        side = takeoff[idx % tlen]
        if side == "R":
            pos = right.index(ch)
            ct_ch = left[pos]
        else:
            pos = left.index(ch)
            ct_ch = right[pos]
        out.append(ct_ch)
        left = permute_left(left, pos)
        right = permute_right(right, pos)
    return "".join(out)

def decipher_extended(ct: str, left_init: str, right_init: str, takeoff: str) -> str:
    left = list(left_init)
    right = list(right_init)
    out = []
    tlen = len(takeoff)
    for idx, ch in enumerate(ct):
        side = takeoff[idx % tlen]
        if side == "R":
            pos = left.index(ch)
            pt_ch = right[pos]
        else:
            pos = right.index(ch)
            pt_ch = left[pos]
        out.append(pt_ch)
        left = permute_left(left, pos)
        right = permute_right(right, pos)
    return "".join(out)

def canonical_pair(left: str, right: str) -> tuple[str, str]:
    """Canonical representative under simultaneous cyclic rotation (A at index 0 of left)."""
    d = left.index("A")
    return left[d:] + left[:d], right[d:] + right[:d]

def run_self_tests() -> None:
    # 1. Rubin (2010) tutorial
    ct1 = encipher_extended(
        "WELLDONEISBETTERTHANWELLSAID",
        "HXUCZVAMDSLKPEFJRIGTWOBNYQ",
        "PTLNBQDEOYSFAVZKGJRIHWXUMC",
        "R",
    )
    assert ct1 == "OAHQHCNYNXTSZJRRHJBYHQKSOUJY", f"Rubin failed: {ct1}"
    assert decipher_extended(ct1, "HXUCZVAMDSLKPEFJRIGTWOBNYQ", "PTLNBQDEOYSFAVZKGJRIHWXUMC", "R") == "WELLDONEISBETTERTHANWELLSAID"

    # 2. Byrne's Exhibit 1 (first 55 chars)
    pt_ex1 = "ALLGOODQQUICKBROWNFOXESJUMPOVERLAZYDOGTOSAVETHEIRPARTYW"
    ct_ex1_exp = "CLYTZPNZKLDDQGFBOOTYSNEPUAGKIUNKNCRINRCVKJNHTOAFQPDPNCV"
    ct_ex1 = encipher_extended(
        pt_ex1,
        "BFVGUHWJKNCPEDQRSTIXYLMOZA",
        "CMOPRTUVJXAYZNBQDSEFGHLWIK",
        "R",
    )
    assert ct_ex1 == ct_ex1_exp, f"Exhibit 1 failed: {ct_ex1}"

    # 3. Exhibit 5 message 3 (first 17 chars)
    ct_ex5 = encipher_extended(
        "WECANCONCEIVETHAT",
        "HNPJRBMYAZTGVKQDIWLOXSFECU",
        "XYCWPIEMTKGABHUDQLVRFSJOZN",
        "RLRLRLLLRLRRRRLRLRLRLLLRLRRRRLRLLRLRLLLRLRLRRRLRLRLRRRRRLRLRLRL",
    )
    assert ct_ex5 == "JZHASQNRTKTTLZDYO", f"Exhibit 5 failed: {ct_ex5}"

    # 4. Calof & Rubin (2015) SENDMONEY
    ct_cr = encipher_extended(
        "SENDMONEY",
        "BGSXMLJWQDKZAIPRHFVCYOETUN",
        "RYUJBDAKVFGOWIPLCZXENHMTQS",
        "RLRRLLLRRRLLLLRRRRRLLLLLLRRRRRR",
    )
    assert ct_cr == "NTVSKYAIF", f"Calof-Rubin failed: {ct_cr}"

    # 5. Solved Exhibit 6 (messages 1-6)
    ex6_L = "RMDFUJZXOQIBAKTNVWSEGHCYLP"
    ex6_R = "ISAVCQLPMZGODUTJKNBFRXEHYW"
    ex6_K = "LRRLRRRLLRLRLLLRLRRLRLRLRRRLRLLRLL"
    ex6_pairs = [
        ("TOHISCOYMISTRESSCOLONAPOEM", "TIHULRZNXNSDGQLMYGNUQQAXFH"),
        ("BYANDREWMARVELLCOMMASIXTEEN", "OYRBQNNZEGZECMZMOMKOAMEBLHB"),
        ("HUNDREDTWENTYONEDASHSIXTEEN", "XANQDWXZSTSJMLRXNSLCYPDJDUO"),
        ("HUNDREDSEVENTYEIGHTSTOP", "XANQDWXOAOJZSYMOXEQELAC"),
        ("HADWEBUTWORLDENOUGHANDTIME", "XMIREDOHSJHHSNQQFHZLLHZMHG"),
        ("THISCOYNESSLADYWERENOCRIME", "TCYXMXFROWACWTYQEVMFITXTOA"),
    ]
    for pt, ct_exp in ex6_pairs:
        ct_got = encipher_extended(pt, ex6_L, ex6_R, ex6_K)
        assert ct_got == ct_exp, f"Exhibit 6 failed on {pt}: got {ct_got} != {ct_exp}"
        assert decipher_extended(ct_got, ex6_L, ex6_R, ex6_K) == pt

    # Verify simultaneous cyclic rotation invariance
    for d in range(26):
        L_rot = ex6_L[d:] + ex6_L[:d]
        R_rot = ex6_R[d:] + ex6_R[:d]
        assert encipher_extended(ex6_pairs[0][0], L_rot, R_rot, ex6_K) == ex6_pairs[0][1]

    print("ALL 5 OFFICIAL REFERENCE VECTORS + CYCLIC INVARIANCE: PASS")

if __name__ == "__main__":
    run_self_tests()
