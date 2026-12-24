"""Runs every activity, minigame and menu in its own process on the test host with random taps; reports script errors and hangs."""
import subprocess, re, sys, concurrent.futures as cf, os, shutil, random
src = open("../upstream/src/Activities.js", encoding="utf8").read(); hs = open("../upstream/src/app/handlers.js", encoding="utf8").read()
acts = [m for m in re.findall(r"^    static (?:async )?(\w+)\(", src, re.M) if not m.startswith("dbg_")]
hand = [m for m in re.findall(r"^    (\w+): (?:async )?function", hs, re.M) if m.startswith(("open_", "show_", "go_"))]
os.makedirs("build/act", exist_ok=True)
seed = "build/act/seed.json"; open("build/act/seed.txt", "w").write("wait 1500\nfile tests/seed.js\nwait 3000\neval 1\n")
subprocess.run(["build/host/host.exe", "--store", seed, "--date", "2026-06-15T12:00:00", "build/act/seed.txt"], capture_output=True)
pet = "Activities.goToHomePlanet,Activities.battle,Activities.goToFortuneTeller,Activities.encounter,App.handlers.open_social_media".split(",")
special = {"App.handlers.open_family_tree": "App.petDefinition", "App.handlers.open_plant_stats": "App.plants[0]", "App.handlers.open_food_stats": "'apple'", "Activities.useItem": "{name:'ball',...App.definitions.item['ball']}", "App.handlers.show_letter": "{headline:'a',text:'b',sender:'c'}", "Activities.goToVacation": "Activities.seaVacation", "Activities.openGenericGift": "{onEnd(){}, onMiddle(){}}", "Activities.getDressed": "()=>{},()=>{}", "Activities.standWork":"", "Activities.redecorRoom": "()=>{}", "Activities.task_foam": "()=>{},()=>{}", "Activities.task_endWork": "100000,50", "Activities.task_floatingHearts": "5", "Activities.receivePurchasedItems":"()=>{}", "Activities.pet": "1000", "Activities.enterDialog": "undefined,'hello'", "Activities.invitePlaydate": "App.petDefinition.friends[0]", "Activities.task_floatingObjects": "5,['resources/img/misc/heart_particle_01.png']", "Activities.task_nonSwayingFloatingObjects": "5,['resources/img/misc/heart_particle_01.png']"}
def run(name):
    rnd = random.Random(name); st = f"build/act/{name}.json"; shutil.copy(seed, st); arg = special.get(name, "App.petDefinition.friends[0]" if name in pet else "")
    s = ["wait 1500", "file tests/rng.js", "eval App.closeAllDisplays();0", f"eval Promise.resolve({name}({arg})).catch(e=>console.log('ASYNC '+e+' '+e.stack));0", "wait 2500", f"shot act_{name}"]
    for i in range(14):
        s += [f"tap {rnd.randint(110, 290)} {rnd.randint(250, 470)}", f"wait {rnd.choice((250, 600, 1200))}"] if i % 4 else [f"pad {rnd.choice((1, 2, 4))}", "wait 400"]
    s += ["wait 6000", f"shot act2_{name}", "eval 'alive '+App.fps", "stats"]; p = f"build/act/{name}.txt"; open(p, "w").write("\n".join(s))
    try: r = subprocess.run(["build/host/host.exe", "--store", st, "--date", "2026-06-15T12:00:00", p], capture_output=True, timeout=180, stdin=subprocess.DEVNULL)
    except subprocess.TimeoutExpired: return name, "TIMEOUT"
    open(f"build/act/{name}.err", "wb").write(r.stderr)
    o = r.stdout.decode("utf8", "replace"); e = [l for l in re.split(r"\n", o)]; bad = []
    for i, l in enumerate(e):
        if re.search(r"rror|ASYNC|rejection|missing|failed", l) and "loadedData" not in l and '"type"' not in l: bad.append((l + " " + " ".join(x.strip() for x in e[i + 1:i + 4]))[:260])
    if r.returncode: bad.append(f"EXIT {r.returncode}")
    if "alive" not in o: bad.append("NOT ALIVE")
    return name, bad
names = [f"Activities.{a}" for a in acts] + [f"App.handlers.{h}" for h in hand]
if len(sys.argv) > 1: names = [n for n in names if any(a in n for a in sys.argv[1:])]
ok = 0
with cf.ThreadPoolExecutor(8) as ex:
    for n, b in ex.map(run, names):
        if b: print("##", n, "\n    ", "\n     ".join(list(dict.fromkeys(b))[:4]) if isinstance(b, list) else b)
        else: ok += 1
print(f"{ok}/{len(names)} clean")
