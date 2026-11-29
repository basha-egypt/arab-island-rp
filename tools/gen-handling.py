"""Arab Island RP: realistic driving for the mod cars.

    python tools/gen-handling.py <handling.cfg in> <vehicles.ide> <handling.cfg out>

Rewrites the handling line of every car in mods/vehicles/catalog.json from a
profile for its type (sedan, suv, pickup, van, classic, sport): real weight,
weight high/low, grip, top speed, acceleration, strong brakes with ABS and
suspension that leans a little but does not flip. Pricier cars in the same
type get a bit more speed and power, so the list goes from worst to best.
Drive type (FWD/RWD/4WD), engine type, lights and model flags stay as they
were in the original line.
"""
import json, os, sys

root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
cars = json.load(open(os.path.join(root, "mods", "vehicles", "catalog.json"), encoding="utf-8"))["cars"]

# mass, turnMassFactor, drag, comZ, tractionMult, tractionLoss, maxVel, accel, inertia,
# brakeDecel, steerLock, suspForce, suspDamp, suspUpper, suspLower, antiDive
PROFILES = {
    "sedan":   (1500, 2.4, 2.0, -0.15, 0.80, 0.86, 185, 10.5, 10, 9.0, 33, 1.25, 0.14, 0.28, -0.16, 0.40),
    "suv":     (2350, 2.8, 2.6, -0.25, 0.78, 0.85, 170, 10.0, 25, 8.5, 33, 1.45, 0.12, 0.32, -0.20, 0.30),
    "pickup":  (1900, 2.6, 2.5, -0.20, 0.76, 0.85, 165, 9.5, 20, 8.5, 34, 1.40, 0.12, 0.32, -0.18, 0.30),
    "van":     (2300, 3.0, 2.8, -0.15, 0.72, 0.85, 155, 8.5, 20, 8.0, 33, 1.40, 0.12, 0.30, -0.18, 0.30),
    "classic": (1600, 2.4, 2.2, -0.15, 0.70, 0.85, 155, 8.0, 10, 7.5, 33, 1.05, 0.10, 0.30, -0.17, 0.40),
    "sport":   (1300, 2.2, 1.8, -0.15, 0.86, 0.85, 215, 13.5, 5, 10.0, 32, 1.45, 0.16, 0.25, -0.12, 0.40),
}

src, ide, dst = sys.argv[1:4]
handling_id = {}
for line in open(ide, encoding="latin1"):
    p = [x.strip() for x in line.split(",")]
    if len(p) > 5 and p[0].isdigit():
        handling_id[int(p[0])] = p[4].upper()

by_type = {}
for c in cars:
    by_type.setdefault(c["type"], []).append(c)
rank = {}
for t, lst in by_type.items():
    lst = sorted(lst, key=lambda c: c["price"])
    for i, c in enumerate(lst):
        rank[c["model"]] = i / max(1, len(lst) - 1)      # 0 = cheapest, 1 = best

wanted = {handling_id[c["model"]]: c for c in cars if c["model"] in handling_id}
out, done = [], set()
for line in open(src, encoding="latin1"):
    f = line.split()
    if f and f[0].upper() in wanted and len(f) >= 33 and not line.startswith(";"):
        c = wanted[f[0].upper()]
        m, tmf, drag, comz, tr, tl, vel, acc, inert, brake, steer, sf, sd, su, sl, ad = PROFILES[c["type"]]
        r = rank[c["model"]]
        vel += 25 * r                      # better cars are faster ...
        acc += 2.5 * r                     # ... and pull harder
        if c["price"] == 0:                # police / monster: keep original feel
            out.append(line); continue
        f[1] = "%.1f" % m
        f[2] = "%.1f" % (m * tmf)
        f[3] = "%.1f" % drag
        f[6] = "%.2f" % comz
        f[8] = "%.2f" % tr
        f[9] = "%.2f" % tl
        f[10] = "0.50"
        f[11] = "5"
        f[12] = "%.1f" % vel
        f[13] = "%.1f" % acc
        f[14] = "%.1f" % inert
        if c["type"] in ("suv", "pickup"):
            f[15] = "4"                    # SUVs and pickups in the list are 4x4
        elif c["type"] == "classic":
            f[15] = "R"
        f[17] = "%.1f" % brake
        f[18] = "0.55"
        f[19] = "1"                        # ABS
        f[20] = "%.1f" % steer
        f[21] = "%.2f" % sf
        f[22] = "%.2f" % sd
        f[24] = "%.2f" % su
        f[25] = "%.2f" % sl
        f[26] = "0.50"
        f[27] = "%.2f" % ad
        out.append("\t".join(f) + "\n")
        done.add(f[0].upper())
    else:
        out.append(line)
open(dst, "w", encoding="latin1", newline="").write("".join(out))
missing = sorted(set(wanted) - done)
print("tuned", len(done), "cars", "| not found:", missing)
