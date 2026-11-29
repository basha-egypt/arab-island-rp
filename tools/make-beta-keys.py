"""Arab Island RP: make the closed-beta tester codes.

    python tools/make-beta-keys.py 200 > beta_keys.txt

Copy beta_keys.txt to the server's scriptfiles folder. The gamemode adds new
codes to its database at start and never removes used ones. Each code works on
one device only (beta.inc)."""
import secrets, sys
ALPHABET = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"   # no 0/O/1/I
n = int(sys.argv[1]) if len(sys.argv) > 1 else 200
seen = set()
while len(seen) < n:
    a = "".join(secrets.choice(ALPHABET) for _ in range(4))
    b = "".join(secrets.choice(ALPHABET) for _ in range(4))
    seen.add("AIRP-%s-%s" % (a, b))
print("\n".join(sorted(seen)))
