import hashlib
import json
import os
import subprocess
import time
from datetime import datetime, timezone
from pathlib import Path

import journal

BASE = Path(__file__).parent
MOTEUR = BASE / "moteur.exe"
URLS = BASE / "urls.txt"
STATE = BASE / "state.json"
ARCHIVE = BASE / "archive"
CURL = os.path.join(os.environ.get("SystemRoot", r"C:\Windows"), "System32", "curl.exe")
ESSAIS = 3
PAUSE = 5  # secondes entre deux essais


def slug(url):
    return hashlib.sha256(url.encode()).hexdigest()[:12]


def telecharger(url, dest):
    """Télécharge avec curl. Renvoie le code HTTP final, ou 0 si échec réseau."""
    r = subprocess.run(
        [CURL, "-sSL", "--max-time", "30", "-A", "archiveur/0.1",
         "-o", str(dest), "-w", "%{http_code}", url],
        capture_output=True, text=True)
    code = r.stdout.strip()
    if r.returncode != 0 or not code.isdigit():
        print(f"  curl a échoué : code retour={r.returncode}, "
              f"sortie={code!r}, erreur={r.stderr.strip()!r}")
        return 0
    return int(code)


def hashes(fichier):
    r = subprocess.run([str(MOTEUR), str(fichier)],
                       capture_output=True, text=True, check=True)
    d = dict(ligne.split("=", 1) for ligne in r.stdout.split())
    return d["brut"], d["texte"]


def texte_nettoye(fichier):
    r = subprocess.run([str(MOTEUR), "--texte", str(fichier)],
                       capture_output=True, check=True)
    return r.stdout


def recuperer(url, tmp):
    """Plusieurs essais : un timeout ou un 503 ne doit jamais passer pour une disparition."""
    code = 0
    for i in range(ESSAIS):
        code = telecharger(url, tmp)
        if 200 <= code < 300:
            break
        if i < ESSAIS - 1:
            time.sleep(PAUSE)
    return code


def sauvegarder(url, tmp, txt):
    dossier = ARCHIVE / slug(url)
    dossier.mkdir(parents=True, exist_ok=True)
    (dossier / "courant.html").write_bytes(tmp.read_bytes())
    (dossier / "courant.txt").write_bytes(txt)


def traiter(url, etat, ts, tmp):
    """Renvoie (evenement, nouvel_etat_ou_None)."""
    prec = etat.get(url)
    code = recuperer(url, tmp)

    if 200 <= code < 300:
        brut, texte = hashes(tmp)
        nouveau = {"brut": brut, "texte": texte, "statut": "OK", "vu": ts}
        if prec is None:
            evt = "NEW"
        elif prec["statut"] == "GONE" or prec["texte"] != texte:
            evt = "CHANGED"
        else:
            return "UNCHANGED", None
        sauvegarder(url, tmp, texte_nettoye(tmp))
        return evt, nouveau

    if code in (404, 410):
        if prec is None:
            return f"ERROR({code}, jamais vue)", None
        if prec["statut"] == "GONE":
            return "STILL_GONE", None
        return "GONE", {**prec, "statut": "GONE", "vu": ts}

    return f"ERROR({code})", None


def commit(ts, n_evt):
    """Ajoute et commite s'il y a quelque chose. Ne plante jamais le cycle."""
    add = subprocess.run(
        ["git", "add", "archive", "journal.jsonl", "state.json", "urls.txt"],
        cwd=BASE, capture_output=True, text=True)
    if add.returncode != 0:
        print(f"  git add : ECHEC ({add.stderr.strip()})")
        return
    # code 0 = rien en attente, code 1 = des changements sont prêts
    if subprocess.run(["git", "diff", "--cached", "--quiet"], cwd=BASE).returncode == 0:
        return
    c = subprocess.run(
        ["git", "commit", "-q", "-m", f"Cycle {ts} : {n_evt} evenement(s)"],
        cwd=BASE, capture_output=True, text=True)
    if c.returncode != 0:
        print(f"  git commit : ECHEC ({c.stderr.strip() or c.stdout.strip()})")


def repliquer():
    """Pousse vers tous les remotes. Un échec n'arrête jamais le cycle."""
    r = subprocess.run(["git", "remote"], cwd=BASE,
                       capture_output=True, text=True, check=True)
    for remote in r.stdout.split():
        try:
            p = subprocess.run(["git", "push", remote, "HEAD"], cwd=BASE,
                               capture_output=True, text=True, timeout=120)
        except subprocess.TimeoutExpired:
            print(f"  push {remote} : ECHEC (délai dépassé)")
            continue
        if p.returncode == 0:
            print(f"  push {remote} : OK")
        else:
            print(f"  push {remote} : ECHEC ({p.stderr.strip()})")


def main():
    etat = json.loads(STATE.read_text(encoding="utf-8")) if STATE.exists() else {}
    urls = [l.strip() for l in URLS.read_text(encoding="utf-8-sig").splitlines()
            if l.strip() and not l.startswith("#")]
    ts = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%SZ")
    ARCHIVE.mkdir(exist_ok=True)
    tmp = ARCHIVE / "tmp.html"
    n_evt = 0

    for url in urls:
        evt, nouveau = traiter(url, etat, ts, tmp)
        if nouveau is not None:
            etat[url] = nouveau
        if evt not in ("UNCHANGED", "STILL_GONE"):
            n_evt += 1
            src = nouveau or {}
            journal.ajouter({"ts": ts, "url": url, "event": evt,
                             "brut": src.get("brut"), "texte": src.get("texte")})
        print(f"[{ts}] {evt:<10} {url}")

    STATE.write_text(json.dumps(etat, indent=2, ensure_ascii=False), encoding="utf-8")
    if tmp.exists():
        tmp.unlink()
    commit(ts, n_evt)
    repliquer()


if __name__ == "__main__":
    main()